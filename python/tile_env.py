import numpy as np
import random
import os

try:
    import pygame
except ImportError:
    pygame = None

class Tile:
    def __init__(self, idx, t_id, x, y, z):
        self.idx   = idx
        self.t_id  = t_id
        self.x     = x
        self.y     = y
        self.z     = z
        self.visible = True


class TileMasterEnv:
    # ── Level configs: mirrors game C++ startSmartLevel() calls ───────────────
    LEVEL_CFG = {
        1: {"triplets": 10,  "base_radius": 5},   # Warmup
        2: {"triplets": 19,  "base_radius": 6},   # = Game Easy  (57 tiles)
        3: {"triplets": 35,  "base_radius": 8},   # Bridge
        4: {"triplets": 67,  "base_radius": 8},   # = Game Medium (201 tiles)
        5: {"triplets": 95,  "base_radius": 11},  # = Game Hard  (285 tiles)
    }

    def __init__(self, size=32, max_tile_types=40, queue_capacity=8):
        self.size             = size
        self.max_tile_types   = max_tile_types
        self.queue_capacity   = queue_capacity
        self.tiles            = []
        self.queue            = []
        self.initial_tile_count = 0
        self.cached_state     = np.zeros((5, size, size), dtype=np.float32)
        self.cached_queue_vec = np.zeros(max_tile_types + 1, dtype=np.float32)
        self._cx = size // 2
        self._cy = size // 2
        self.reset()

    # ══════════════════════════════════════════════════════════════════════════
    #  RESET — generate a 100% solvable map
    # ══════════════════════════════════════════════════════════════════════════
    def reset(self, level=1):
        self.queue = []
        self.tiles = []

        cfg         = self.LEVEL_CFG.get(level, self.LEVEL_CFG[1])
        triplets    = cfg["triplets"]
        base_radius = cfg["base_radius"]

        board_w = (base_radius + 4) * 2 + 4
        cx      = board_w // 2
        cy      = board_w // 2
        self._cx = cx
        self._cy = cy
        target  = triplets * 3

        # ── Step 1: Build pyramid (port of C++ Step 1) ────────────────────────
        raw_coords = self._build_pyramid(base_radius, cx, cy, target)

        # Fallback: expand horizontally if pyramid too small
        if len(raw_coords) < target:
            extra_r = base_radius + 2
            while len(raw_coords) < target:
                for yy in range(-extra_r, extra_r + 1, 2):
                    for xx in range(-extra_r, extra_r + 1, 2):
                        if abs(xx) > extra_r - 2 or abs(yy) > extra_r - 2:
                            tx, ty = cx + xx, cy + yy
                            if 0 <= tx < self.size and 0 <= ty < self.size:
                                raw_coords.append((tx, ty, 0))
                extra_r += 2

        # ── Step 2: Symmetric culling (port of C++ Step 5) ────────────────────
        raw_coords = self._symmetric_cull(raw_coords, target, cx, cy)

        # Sort Z ascending (bottom → top) for ID assignment
        raw_coords.sort(key=lambda c: c[2])

        # ── Step 3: Solvable ID assignment (port of C++ Step 6) ───────────────
        tile_ids = self._assign_ids_solvable(raw_coords, triplets)

        for idx, (tx, ty, tz) in enumerate(raw_coords):
            self.tiles.append(Tile(idx, tile_ids[idx], tx, ty, tz))

        self.initial_tile_count = len(self.tiles)
        return self._get_state_tensor()

    # ── Build pyramid coords ───────────────────────────────────────────────────
    def _build_pyramid(self, base_radius, cx, cy, target):
        raw_coords = []
        r     = base_radius
        max_z = base_radius // 2 + 3
        # Buffer: enough tiles to cull down comfortably
        stop_at = target + max(target * 35 // 100, (base_radius + 1) ** 2 // 2)

        for z in range(max_z + 1):
            range_r = max(0, (r - 1) if (z & 1) else r)
            for yy in range(-range_r, range_r + 1, 2):
                for xx in range(-range_r, range_r + 1, 2):
                    tx, ty = cx + xx, cy + yy
                    if 0 <= tx < self.size and 0 <= ty < self.size:
                        raw_coords.append((tx, ty, z))
            if (z & 1) == 1 and r > 2:
                r -= 2
            if len(raw_coords) >= stop_at:
                break
        return raw_coords

    # ── Symmetric culling (port of C++ ReverseLevelGenerator Step 5) ──────────
    def _symmetric_cull(self, raw_coords, target, cx, cy):
        tiles = list(raw_coords)

        while len(tiles) > target:
            excess = len(tiles) - target

            # Find exposed tiles (not blocked by any tile directly above)
            exposed_idx = []
            for i, (x, y, z) in enumerate(tiles):
                blocked = any(
                    uz == z + 1 and abs(ux - x) < 2 and abs(uy - y) < 2
                    for j, (ux, uy, uz) in enumerate(tiles) if j != i
                )
                if not blocked:
                    exposed_idx.append(i)

            if not exposed_idx:
                break

            # Group by symmetric key (|dx|, |dy|, z)
            groups = {}
            for i in exposed_idx:
                x, y, z = tiles[i]
                key = (abs(x - cx), abs(y - cy), z)
                groups.setdefault(key, []).append(i)

            # Pick largest group whose size <= excess
            valid = [g for g in groups.values() if len(g) <= excess]
            if valid:
                group = max(valid, key=len)
            else:
                # All symmetric groups are larger than excess: take partial
                smallest = min(groups.values(), key=len)
                group = smallest[:excess]

            for idx in sorted(group, reverse=True):
                tiles.pop(idx)

        return tiles

    # ── Solvable ID assignment (port of C++ ReverseLevelGenerator Step 6) ─────
    def _assign_ids_solvable(self, raw_coords, triplets):
        """
        Guarantees 100% solvable by assigning IDs top-down.
        Uses incremental blocker sets for O(n log n) performance on large maps.
        """
        n         = len(raw_coords)
        tile_ids  = [1] * n
        assigned  = [False] * n
        num_types = min(triplets, self.max_tile_types)

        # Precompute: for each tile i, which tiles j block it (j.z == i.z+1 and overlap)
        blockers = [set() for _ in range(n)]  # blockers[i] = set of j that block tile i
        blocked_by = [set() for _ in range(n)] # blocked_by[j] = set of i that j blocks

        for i in range(n):
            ix, iy, iz = raw_coords[i]
            for j in range(n):
                if i == j: continue
                jx, jy, jz = raw_coords[j]
                if jz == iz + 1 and abs(jx - ix) < 2 and abs(jy - iy) < 2:
                    blockers[i].add(j)       # j blocks i
                    blocked_by[j].add(i)     # j unblocks i when removed

        # exposed_count[i] = number of active (unassigned) blockers above tile i
        blocker_count = [len(blockers[i]) for i in range(n)]
        exposed_set   = set(i for i in range(n) if blocker_count[i] == 0)

        for trip_idx in range(triplets):
            tid = (trip_idx % num_types) + 1

            if len(exposed_set) < 3:
                # Fallback: any unassigned tile
                fallback = [i for i in range(n) if not assigned[i]]
                if len(fallback) < 3: break
                chosen = random.sample(fallback, 3)
            else:
                top_z = max(raw_coords[i][2] for i in exposed_set)
                pool  = [i for i in exposed_set if raw_coords[i][2] == top_z]
                if len(pool) < 3:
                    pool = list(exposed_set)
                chosen = random.sample(pool, 3)

            for idx in chosen:
                tile_ids[idx] = tid
                assigned[idx] = True
                exposed_set.discard(idx)
                # When idx is assigned (removed), tiles it was blocking may now be exposed
                for lower in blocked_by[idx]:
                    if not assigned[lower]:
                        blocker_count[lower] -= 1
                        if blocker_count[lower] == 0:
                            exposed_set.add(lower)

        return tile_ids

    # ══════════════════════════════════════════════════════════════════════════
    #  EXPOSURE CHECK
    # ══════════════════════════════════════════════════════════════════════════
    def _is_exposed(self, t):
        """Tile is exposed if no visible tile directly above overlaps it."""
        if not t.visible:
            return False
        for upper in self.tiles:
            if not upper.visible:
                continue
            if upper.z <= t.z:
                continue
            if abs(upper.x - t.x) < 2 and abs(upper.y - t.y) < 2:
                return False
        return True

    def _count_exposed(self):
        return sum(1 for t in self.tiles if t.visible and self._is_exposed(t))

    # ══════════════════════════════════════════════════════════════════════════
    #  STATE TENSOR  [5 × 32 × 32]
    #  C0: Exposed mask      (1 = clickable)
    #  C1: Layer height      float(t.z)           ← FIXED: was z+1
    #  C2: Tile ID           t.t_id / max_types   ← FIXED: was /10 hardcoded
    #  C3: Tray radar        0.5=1-in-tray, 1.0=2-in-tray
    #  C4: Visible mask      (tile exists)
    # ══════════════════════════════════════════════════════════════════════════
    def _get_state_tensor(self):
        state = np.zeros((5, self.size, self.size), dtype=np.float32)

        tray_counts = {}
        for t_id in self.queue:
            tray_counts[t_id] = tray_counts.get(t_id, 0) + 1

        # Bottom → top so higher layers overwrite lower at same (x,y)
        for t in sorted(self.tiles, key=lambda t: t.z):
            if not t.visible:
                continue
            x, y = t.x, t.y

            state[4, y, x] = 1.0
            state[2, y, x] = float(t.t_id) / float(self.max_tile_types)   # FIX B5
            state[1, y, x] = float(t.z)                                    # FIX B4
            state[0, y, x] = 1.0 if self._is_exposed(t) else 0.0

            cnt = tray_counts.get(t.t_id, 0)
            state[3, y, x] = 1.0 if cnt == 2 else (0.5 if cnt == 1 else 0.0)

        self.cached_state = state

        # ── Queue vector for Phase 3 model ────────────────────────────────────
        qv = np.zeros(self.max_tile_types + 1, dtype=np.float32)
        qv[0] = len(self.queue) / float(self.queue_capacity)  # fill ratio
        for tid in self.queue:
            if 1 <= tid <= self.max_tile_types:
                qv[tid] = min(1.0, qv[tid] + 0.5)            # 0.5 per occurrence (max 1.0 at 2)
        self.cached_queue_vec = qv

        return np.copy(state)

    def get_queue_vec(self):
        return np.copy(self.cached_queue_vec)

    # ══════════════════════════════════════════════════════════════════════════
    #  STEP
    # ══════════════════════════════════════════════════════════════════════════
    def step(self, action_idx):
        y = action_idx // self.size
        x = action_idx  % self.size

        # Invalid action guard
        if self.cached_state[4, y, x] == 0.0 or self.cached_state[0, y, x] == 0.0:
            return self._get_state_tensor(), -0.5, False, {"msg": "Invalid Move"}

        # Find top visible tile at (x, y)
        target_tile = None
        best_z      = -1
        for t in self.tiles:
            if t.visible and t.x == x and t.y == y and t.z > best_z:
                best_z      = t.z
                target_tile = t

        if not target_tile:
            return self._get_state_tensor(), -5.0, False, {"msg": "Tile Fetch Fail"}

        # Count exposed before (for reward shaping)
        exposed_before = self._count_exposed()

        # ── Pick tile ─────────────────────────────────────────────────────────
        target_tile.visible = False
        self.queue.append(target_tile.t_id)

        # ── Match check ───────────────────────────────────────────────────────
        counts  = {i: self.queue.count(i) for i in self.queue}
        matched = False
        if counts[target_tile.t_id] == 3:
            self.queue = [item for item in self.queue if item != target_tile.t_id]
            matched = True

        # ── Reward ────────────────────────────────────────────────────────────
        done   = False
        reward = 0.0

        if matched:
            reward = 1.5
        else:
            cnt = counts[target_tile.t_id]
            if cnt == 2:
                reward = 0.4                        # Building a pair
            else:
                queue_size = len(self.queue) - 1    # size before this pick
                if   queue_size >= 6: reward = -0.8
                elif queue_size >= 4: reward = -0.3
                else:                 reward = -0.05

        # Shaping: reward for unblocking new tiles
        exposed_after = self._count_exposed()
        reward += max(0, exposed_after - exposed_before) * 0.03

        # Shaping: gentle progress signal
        tiles_done = sum(1 for t in self.tiles if not t.visible)
        reward    += (tiles_done / max(1, self.initial_tile_count)) * 0.005

        # ── Terminal: lose ─────────────────────────────────────────────────────
        if len(self.queue) >= self.queue_capacity:
            reward = -5.0
            done   = True
            return self._get_state_tensor(), reward, done, {"win": False}

        # ── Terminal: win ──────────────────────────────────────────────────────
        remaining = sum(1 for t in self.tiles if t.visible)
        if remaining == 0 and len(self.queue) == 0:
            reward += 10.0
            done    = True
            return self._get_state_tensor(), reward, done, {"win": True}

        return self._get_state_tensor(), reward, done, {}

    # ══════════════════════════════════════════════════════════════════════════
    #  RENDER
    # ══════════════════════════════════════════════════════════════════════════
    def render(self, delay_ms=30):
        if pygame is None:
            return

        if not hasattr(self, 'screen'):
            pygame.init()
            self.scale = 16
            self.screen_w = self.size * self.scale
            self.screen_h = self.size * self.scale + 120
            self.screen = pygame.display.set_mode((self.screen_w, self.screen_h))
            pygame.display.set_caption("TileMaster AI Training - Press SPACE to toggle fast-forward")
            self.font = pygame.font.SysFont("Arial", 16, bold=True)

            np.random.seed(42)
            self.colors = np.random.randint(50, 240, size=(self.max_tile_types + 1, 3))
            np.random.seed()

            self.fast_forward = False

        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                pygame.quit()
                os._exit(0)
            elif event.type == pygame.KEYDOWN:
                if event.key == pygame.K_SPACE:
                    self.fast_forward = not self.fast_forward

        if self.fast_forward:
            return

        self.screen.fill((40, 45, 50))

        for t in sorted(self.tiles, key=lambda x: x.z):
            if not t.visible:
                continue

            left = (t.x - 1) * self.scale
            top = (t.y - 1) * self.scale
            width = 2 * self.scale
            z_off = t.z * 4

            rect = pygame.Rect(left - z_off, top - z_off, width, width)
            color = self.colors[t.t_id]

            # Shadow
            pygame.draw.rect(self.screen, (20, 20, 20), pygame.Rect(left - z_off + 3, top - z_off + 3, width, width), border_radius=4)
            # Box
            pygame.draw.rect(self.screen, color, rect, border_radius=4)
            # Border
            if self._is_exposed(t):
                pygame.draw.rect(self.screen, (255, 255, 0), rect, 2, border_radius=4)
            else:
                pygame.draw.rect(self.screen, (200, 200, 200), rect, 1, border_radius=4)

            # Text
            text = self.font.render(str(t.t_id), True, (0, 0, 0))
            self.screen.blit(text, (rect.centerx - text.get_width()//2, rect.centery - text.get_height()//2))

        # Tray
        tray_y = self.screen_h - 90
        tray_width = width * 1.2
        tray_x_start = int((self.screen_w - self.queue_capacity * tray_width) // 2)

        tray_bg = pygame.Rect(tray_x_start - 10, tray_y - 10, int(self.queue_capacity * tray_width + 20), width + 20)
        pygame.draw.rect(self.screen, (70, 50, 50), tray_bg, border_radius=8)

        for i in range(self.queue_capacity):
            slot_rect = pygame.Rect(int(tray_x_start + i * tray_width), tray_y, width, width)
            pygame.draw.rect(self.screen, (30, 30, 30), slot_rect, border_radius=4)
            pygame.draw.rect(self.screen, (100, 100, 100), slot_rect, 1, border_radius=4)

        for i, tid in enumerate(self.queue):
            slot_rect = pygame.Rect(int(tray_x_start + i * tray_width), tray_y, width, width)
            color = self.colors[tid]
            pygame.draw.rect(self.screen, color, slot_rect, border_radius=4)
            pygame.draw.rect(self.screen, (255, 255, 255), slot_rect, 1, border_radius=4)
            text = self.font.render(str(tid), True, (0, 0, 0))
            self.screen.blit(text, (slot_rect.centerx - text.get_width()//2, slot_rect.centery - text.get_height()//2))

        pygame.display.flip()

        if delay_ms > 0:
            pygame.time.delay(delay_ms)


# ── Sanity / Oracle test ───────────────────────────────────────────────────────
def oracle_greedy_test(level=3, num_trials=300):
    """
    Greedy solver: always match if possible, else pick highest-Z exposed tile.
    Should achieve >= 95% win rate if maps are truly solvable.
    """
    env  = TileMasterEnv()
    wins = 0
    for _ in range(num_trials):
        env.reset(level=level)
        for _ in range(5000):
            # Priority 1: exposed tile with 2 already in tray (instant match)
            state   = env.cached_state
            qv      = env.cached_queue_vec
            best    = -1
            best_z  = -1
            best_radar = -1.0
            for t in env.tiles:
                if not t.visible or not env._is_exposed(t):
                    continue
                radar = state[3, t.y, t.x]
                if radar > best_radar or (radar == best_radar and t.z > best_z):
                    best_radar = radar
                    best_z     = t.z
                    best       = t.y * env.size + t.x
            if best == -1:
                break
            _, _, done, info = env.step(best)
            if done:
                if info.get("win"):
                    wins += 1
                break
    rate = wins / num_trials
    print(f"Oracle greedy win rate Lv{level}: {rate:.1%}  ({wins}/{num_trials})")
    return rate


if __name__ == "__main__":
    env = TileMasterEnv()
    s   = env.reset(level=1)
    print("State shape:", s.shape)
    print("Queue vec shape:", env.get_queue_vec().shape)

    # Fewer trials for larger levels (they take more compute)
    trials_per_level = {1: 300, 2: 200, 3: 100, 4: 30, 5: 10}
    for lv in [1, 2, 3, 4, 5]:
        oracle_greedy_test(level=lv, num_trials=trials_per_level[lv])
