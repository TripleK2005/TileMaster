import torch
import torch.nn as nn
import torch.optim as optim
import random
import numpy as np
import os
import copy
from collections import deque
from tile_env import TileMasterEnv

# ══════════════════════════════════════════════════════════════════════════════
#  Curriculum levels — mirrors game C++ difficulties exactly
# ══════════════════════════════════════════════════════════════════════════════
LEVELS = {
    1: {"triplets": 10,  "base_radius": 5},   # Warmup
    2: {"triplets": 19,  "base_radius": 6},   # = Game Easy
    3: {"triplets": 35,  "base_radius": 8},   # Bridge
    4: {"triplets": 67,  "base_radius": 8},   # = Game Medium
    5: {"triplets": 95,  "base_radius": 11},  # = Game Hard
}
MAX_LEVEL       = 5
MAX_TILE_TYPES  = 40   # must match TileMasterEnv.max_tile_types


# ══════════════════════════════════════════════════════════════════════════════
#  Model: Spatial CNN + Queue Embedding (Phase 3)
# ══════════════════════════════════════════════════════════════════════════════
class TileMasterNet(nn.Module):
    """
    Input A : board state  [B, 5, 32, 32]
    Input B : queue vector [B, MAX_TILE_TYPES+1]  (fill_ratio + per-type counts)
    Output  : Q-value map  [B, 1024]  (= 32×32 flattened)
    """
    def __init__(self, num_tile_types=MAX_TILE_TYPES):
        super().__init__()
        self.num_tile_types = num_tile_types
        queue_in = num_tile_types + 1   # fill ratio + one slot per type

        # ── Spatial encoder ──────────────────────────────────────────────────
        self.enc1 = nn.Conv2d(5,  32, kernel_size=3, padding=1)
        self.enc2 = nn.Conv2d(32, 64, kernel_size=3, stride=2, padding=1)
        self.enc3 = nn.Conv2d(64, 64, kernel_size=3, stride=2, padding=1)

        # ── Spatial decoder ──────────────────────────────────────────────────
        self.dec1 = nn.ConvTranspose2d(64, 64, kernel_size=4, stride=2, padding=1)
        self.dec2 = nn.ConvTranspose2d(64, 32, kernel_size=4, stride=2, padding=1)

        # ── Queue encoder — projects to 32×32 spatial ────────────────────────
        self.queue_enc = nn.Sequential(
            nn.Linear(queue_in, 128),
            nn.ReLU(),
            nn.Linear(128, 32 * 32),
            nn.Sigmoid(),               # keep in [0, 1] like other channels
        )

        # ── Q-head: 5 input + 32 spatial + 1 queue channel → 1 ────────────────
        self.q_head = nn.Conv2d(5 + 32 + 1, 1, kernel_size=1)

    def forward(self, x, queue_vec):
        # Spatial path
        e1 = torch.relu(self.enc1(x))
        e2 = torch.relu(self.enc2(e1))
        e3 = torch.relu(self.enc3(e2))
        d1 = torch.relu(self.dec1(e3))
        d2 = torch.relu(self.dec2(d1))          # [B, 32, 32, 32]

        # Queue path
        q_feat    = self.queue_enc(queue_vec)              # [B, 1024]
        q_spatial = q_feat.view(-1, 1, 32, 32)            # [B,  1, 32, 32]

        # Direct skip connection from input x ensures pixel-perfect feature alignment
        combined  = torch.cat([x, d2, q_spatial], dim=1)  # [B, 38, 32, 32]
        q_map     = self.q_head(combined)
        return q_map.view(q_map.size(0), -1)              # [B, 1024]


# ══════════════════════════════════════════════════════════════════════════════
#  Prioritized Experience Replay (PER)
# ══════════════════════════════════════════════════════════════════════════════
class PrioritizedReplayBuffer:
    def __init__(self, capacity, alpha=0.6):
        self.capacity   = capacity
        self.alpha      = alpha
        self.buffer     = []
        self.priorities = np.zeros(capacity, dtype=np.float32)
        self.pos        = 0
        self.size       = 0

    def push(self, state, queue_vec, action, reward, next_state, next_queue_vec, done):
        max_prio = self.priorities[:self.size].max() if self.size > 0 else 1.0
        entry    = (state, queue_vec, action, reward, next_state, next_queue_vec, done)
        if self.size < self.capacity:
            self.buffer.append(entry)
            self.size += 1
        else:
            self.buffer[self.pos] = entry
        self.priorities[self.pos] = max_prio
        self.pos = (self.pos + 1) % self.capacity

    def sample(self, batch_size, beta=0.4):
        prios = self.priorities[:self.size]
        probs = (prios ** self.alpha)
        probs /= probs.sum()
        indices = np.random.choice(self.size, batch_size, replace=False, p=probs)
        weights = (self.size * probs[indices]) ** (-beta)
        weights /= weights.max()

        batch = [self.buffer[i] for i in indices]
        states, qvecs, actions, rewards, next_states, next_qvecs, dones = map(
            np.stack, zip(*batch))
        return (states, qvecs, actions, rewards, next_states, next_qvecs, dones,
                weights.astype(np.float32), indices)

    def update_priorities(self, indices, td_errors):
        for idx, err in zip(indices, td_errors):
            self.priorities[idx] = (abs(err) + 1e-6) ** self.alpha

    def __len__(self):
        return self.size


# ══════════════════════════════════════════════════════════════════════════════
#  DQN Agent (Double DQN + PER + Queue Embedding)
# ══════════════════════════════════════════════════════════════════════════════
class DQNAgent:
    PTH_PATH = os.path.normpath(
        os.path.join(os.path.dirname(__file__), "..", "assets", "bot_brain.pth"))

    def __init__(self, device):
        self.device = device
        self.net        = TileMasterNet().to(device)
        self.target_net = TileMasterNet().to(device)

        # ── Load checkpoint if exists ────────────────────────────────────────
        if os.path.exists(self.PTH_PATH):
            ck = torch.load(self.PTH_PATH, map_location=device, weights_only=False)
            if isinstance(ck, dict) and "model" in ck:
                try:
                    self.net.load_state_dict(ck["model"])
                    self.epsilon       = float(ck.get("epsilon", 1.0))
                    self.starting_level = int(ck.get("level", 1))
                    print(f"Checkpoint loaded (Lv{self.starting_level}, eps={self.epsilon:.5f})")
                except Exception as e:
                    print(f"Checkpoint incompatible ({e}), starting fresh.")
                    self.epsilon        = 1.0
                    self.starting_level = 1
            else:
                self.epsilon        = 1.0
                self.starting_level = 1
        else:
            print("No checkpoint -- training from scratch.")
            self.epsilon        = 1.0
            self.starting_level = 1

        self.target_net.load_state_dict(self.net.state_dict())
        self.target_net.eval()

        self.optimizer     = optim.RMSprop(self.net.parameters(), lr=2.5e-4, alpha=0.95, eps=0.01)
        self.memory        = PrioritizedReplayBuffer(capacity=200_000, alpha=0.6)
        self.batch_size    = 256
        self.gamma         = 0.99
        self.epsilon_min   = 0.00001
        self.epsilon_decay = 0.9985
        self.beta_start    = 0.4
        self.beta_end      = 1.0
        self.beta_steps    = 20_000

    def _to_tensor(self, arr):
        return torch.FloatTensor(arr).to(self.device)

    def act(self, state, queue_vec):
        if random.random() < self.epsilon:
            valid = np.where(state[0].flatten() == 1.0)[0]
            return random.choice(valid) if len(valid) > 0 else random.randint(0, 1023)

        with torch.no_grad():
            s  = self._to_tensor(state).unsqueeze(0)
            qv = self._to_tensor(queue_vec).unsqueeze(0)
            q  = self.net(s, qv)

            mask = self._to_tensor(state[0].flatten())
            q[0] = q[0].masked_fill(mask == 0.0, -1e9)     # mask out invalid actions
            return q.argmax().item()

    def update(self, step_global):
        if len(self.memory) < self.batch_size:
            return 0.0

        # Anneal beta for importance sampling
        frac = min(1.0, step_global / self.beta_steps)
        beta = self.beta_start + frac * (self.beta_end - self.beta_start)

        (states, qvecs, actions, rewards, next_states, next_qvecs, dones,
         weights, indices) = self.memory.sample(self.batch_size, beta)

        states      = self._to_tensor(states)
        qvecs       = self._to_tensor(qvecs)
        actions     = torch.LongTensor(actions).unsqueeze(1).to(self.device)
        rewards     = self._to_tensor(rewards).unsqueeze(1)
        next_states = self._to_tensor(next_states)
        next_qvecs  = self._to_tensor(next_qvecs)
        dones       = self._to_tensor(dones).unsqueeze(1)
        weights     = self._to_tensor(weights).unsqueeze(1)

        # Current Q
        curr_Q = self.net(states, qvecs).gather(1, actions)

        # Double DQN target
        with torch.no_grad():
            next_q_online   = self.net(next_states, next_qvecs)
            next_masks      = next_states[:, 0, :, :].reshape(self.batch_size, -1)
            
            # Use masked_fill for robust invalid action masking
            next_q_online   = next_q_online.masked_fill(next_masks == 0.0, -1e9)
            best_actions    = next_q_online.argmax(1, keepdim=True)

            next_q_target   = self.target_net(next_states, next_qvecs)
            next_q_target   = next_q_target.masked_fill(next_masks == 0.0, -1e9)
            next_Q          = next_q_target.gather(1, best_actions)

            # Mask deadlock states (no valid moves → next_Q = 0)
            has_valid       = (next_masks.sum(dim=1, keepdim=True) > 0).float()
            next_Q          = next_Q * has_valid

            target_Q        = rewards + (1 - dones) * self.gamma * next_Q
            target_Q        = target_Q.clamp(-50.0, 50.0)  # Bulletproof against explosion

        # Weighted Huber loss (PER)
        td_errors = (curr_Q - target_Q).detach().cpu().numpy().flatten()
        self.memory.update_priorities(indices, td_errors)

        loss = (weights * nn.SmoothL1Loss(reduction='none')(curr_Q, target_Q)).mean()

        self.optimizer.zero_grad()
        loss.backward()
        torch.nn.utils.clip_grad_norm_(self.net.parameters(), max_norm=1.0)
        self.optimizer.step()
        self.soft_update()
        return loss.item()

    def sync_target(self):
        self.target_net.load_state_dict(self.net.state_dict())
        
    def soft_update(self, tau=0.005):
        for target_param, local_param in zip(self.target_net.parameters(), self.net.parameters()):
            target_param.data.copy_(tau * local_param.data + (1.0 - tau) * target_param.data)


# ══════════════════════════════════════════════════════════════════════════════
#  ONNX Export (2-input model: board + queue)
# ══════════════════════════════════════════════════════════════════════════════
def export_onnx(model, path):
    model.eval()

    os.makedirs(os.path.dirname(path), exist_ok=True)
    device      = next(model.parameters()).device
    dummy_board = torch.randn(1, 5, 32, 32).to(device)
    dummy_qvec  = torch.randn(1, MAX_TILE_TYPES + 1).to(device)

    torch.onnx.export(
        model,
        (dummy_board, dummy_qvec),
        path,
        export_params=True,
        opset_version=14,
        do_constant_folding=True,
        input_names=["input", "queue_vec"],
        output_names=["output"],
        dynamic_axes={
            "input":     {0: "batch_size"},
            "queue_vec": {0: "batch_size"},
            "output":    {0: "batch_size"},
        },
    )

    import onnx
    proto = onnx.load(path, load_external_data=True)
    proto.ir_version = 9
    onnx.save(proto, path, save_as_external_data=True,
              all_tensors_to_one_file=True,
              location=os.path.basename(path) + ".data")
    print(f"ONNX exported -> {path}")


# ══════════════════════════════════════════════════════════════════════════════
#  TRAINING LOOP
# ══════════════════════════════════════════════════════════════════════════════
def train():
    # ── Device ───────────────────────────────────────────────────────────────
    if torch.cuda.is_available():
        device = torch.device("cuda")
        print(f"[GPU] {torch.cuda.get_device_name(0)}")
    elif torch.backends.mps.is_available():
        device = torch.device("mps")
        print("[GPU] Apple Silicon")
    else:
        device = torch.device("cpu")
        print("[CPU] No GPU found, using CPU")

    env   = TileMasterEnv()
    agent = DQNAgent(device)

    export_path = os.path.normpath(
        os.path.join(os.path.dirname(__file__), "..", "assets", "bot_model.onnx"))

    # ── Curriculum state ──────────────────────────────────────────────────────
    episodes          = 30_000
    current_level     = agent.starting_level
    promote_threshold = 0.65
    eval_window       = 150
    win_history       = []
    global_step       = 0

    for ep in range(episodes):
        state     = env.reset(level=current_level)
        queue_vec = env.get_queue_vec()
        total_reward = 0.0
        total_loss   = 0.0
        steps        = 0
        won          = False

        # max_steps scales with map size
        cfg       = LEVELS[current_level]
        max_steps = cfg["triplets"] * 3 * 3

        while True:
            env.render(delay_ms=20)
            
            action = agent.act(state, queue_vec)
            next_state, reward, done, info = env.step(action)
            next_queue_vec = env.get_queue_vec()

            agent.memory.push(
                state, queue_vec, action, reward,
                next_state, next_queue_vec, float(done))

            if steps % 4 == 0:
                loss        = agent.update(global_step)
                total_loss += loss

            state     = next_state
            queue_vec = next_queue_vec
            total_reward += reward
            steps        += 1
            global_step  += 1

            if done:
                won = info.get("win", False)
                break
            if steps >= max_steps:
                break

        # Removed hard target network sync here since we use soft_update on every step

        # ── Epsilon decay ────────────────────────────────────────────────────
        if agent.epsilon > agent.epsilon_min:
            agent.epsilon *= agent.epsilon_decay

        # ── Win rate tracking ────────────────────────────────────────────────
        win_history.append(1 if won else 0)
        if len(win_history) > eval_window:
            win_history.pop(0)
        win_rate = sum(win_history) / len(win_history) if win_history else 0.0

        avg_loss = total_loss / max(1, steps // 4)
        print(
            f"Ep {ep+1:05d}/{episodes} | Lv:{current_level} | "
            f"R:{total_reward:7.1f} | Loss:{avg_loss:.3f} | "
            f"eps:{agent.epsilon:.5f} | WR:{win_rate:.0%}",
            flush=True
        )

        # ── Level promotion ───────────────────────────────────────────────────
        if (current_level < MAX_LEVEL
                and len(win_history) >= eval_window
                and win_rate >= promote_threshold):
            current_level += 1
            win_history.clear()
            agent.epsilon = max(0.5, agent.epsilon * 2.0)
            # Keep recent experience, trim old
            while len(agent.memory.buffer) > 2000:
                agent.memory.buffer.pop(0)
                agent.memory.size = len(agent.memory.buffer)
            print(f"\n{'='*60}")
            print(f"  LEVEL UP! -> Level {current_level}  (WR {win_rate:.0%})")
            print(f"  Epsilon reset -> {agent.epsilon:.2f}")
            print(f"{'='*60}\n")

        # ── Periodic save ─────────────────────────────────────────────────────
        if (ep + 1) % 100 == 0:
            _save(agent, export_path, current_level)

    # ── Final save ────────────────────────────────────────────────────────────
    _save(agent, export_path, current_level)
    print("Training complete! Restart TileMasterAI.exe to use the new model.")


def _save(agent, export_path, level):
    export_onnx(agent.net, export_path)
    torch.save({
        "model":   agent.net.state_dict(),
        "epsilon": agent.epsilon,
        "level":   level,
    }, agent.PTH_PATH)
    print(f"Saved -> {agent.PTH_PATH}")

    # Copy to build/assets/
    import shutil, glob
    build_assets = os.path.normpath(
        os.path.join(os.path.dirname(__file__), "..", "build", "assets"))
    os.makedirs(build_assets, exist_ok=True)
    for f in glob.glob(export_path + "*"):
        shutil.copy2(f, build_assets)


if __name__ == "__main__":
    train()
