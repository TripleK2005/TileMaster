#include "BoardState.h"
#include "Zobrist.h"
#include <map>

// Re-implementing isExposed logic from Board.cpp
// Re-implementing isExposed logic from Board.cpp
bool BoardState::isExposed(int tileIndex) const {
  const auto &lower = tiles[tileIndex];
  if (!lower.visible)
    return false;

  // Strict vertical check: blocked if ANY tile intersects this tile with z >
  // lower.z Tiles are logically 2x2 units. Intersection condition: abs(dx) < 2
  // && abs(dy) < 2
  for (const auto &upper : tiles) {
    if (!upper.visible)
      continue;
    if (upper.z <= lower.z)
      continue; // Only look above

    // Check intersection
    if (std::abs(upper.x - lower.x) < 2 && std::abs(upper.y - lower.y) < 2) {
      return false;
    }
  }
  return true;
}

std::vector<int> BoardState::getLegalMoves() const {
  std::vector<int> moves;
  if (queue.size() >= queueCapacity)
    return moves;

  for (size_t i = 0; i < tiles.size(); ++i) {
    if (tiles[i].visible && isExposed((int)i)) {
      moves.push_back((int)i);
    }
  }
  return moves;
}

void BoardState::computeInitialHash() { zHash = Zobrist::compute(*this); }

int BoardState::applyMove(int tileIndex) {
  if (tileIndex < 0 || tileIndex >= (int)tiles.size())
    return -1;
  TileState &t = tiles[tileIndex];
  if (!t.visible)
    return -1;

  // 1. Remove tile from board (Update Hash)
  zHash ^= Zobrist::getTileSignature(tileIndex);
  t.visible = false;

  // 2. Remove OLD Queue Hash (simpler to just rehash queue part or XOR out old
  // queue) Since queue is small, we can XOR out current queue items
  for (int i = 0; i < (int)queue.size(); ++i) {
    zHash ^= Zobrist::getQueueSignature(i, queue[i]);
  }

  // 3. Move to queue
  queue.push_back(t.id);

  // 4. Check matches
  int count = 0;
  int matchedId = -1;
  for (int id : queue) {
    if (id == t.id)
      count++;
  }

  if (count >= 3) {
    std::vector<int> nextQueue;
    int removed = 0;
    for (int id : queue) {
      if (id == t.id && removed < 3) {
        removed++;
        continue;
      }
      nextQueue.push_back(id);
    }
    queue = nextQueue;
    score += 10;
    matchedId = t.id;
  }

  // 5. Add NEW Queue Hash
  for (int i = 0; i < (int)queue.size(); ++i) {
    zHash ^= Zobrist::getQueueSignature(i, queue[i]);
  }

  return matchedId;
}

bool BoardState::isWin() const {
  if (!queue.empty())
    return false;
  for (const auto &t : tiles) {
    if (t.visible)
      return false;
  }
  return true;
}

bool BoardState::isLose() const { return queue.size() >= queueCapacity; }

void BoardState::getStateTensor(std::vector<float> &outBuffer, int maxW,
                                int maxH) const {
  int channels = 5;
  outBuffer.assign(channels * maxW * maxH, 0.0f);

  // 1. Đếm số lượng tile đang có trong khay (Radar)
  std::map<int, int> trayCounts;
  for (int t_id : queue) {
    trayCounts[t_id]++;
  }

  // 2. Sắp xếp tile từ dưới lên trên (Bottom to Top)
  // Giống hệt Python: sorted_tiles = sorted(self.tiles, key=lambda tx: tx.z)
  std::vector<int> sortedIndices;
  for (size_t i = 0; i < tiles.size(); ++i) {
    if (tiles[i].visible)
      sortedIndices.push_back((int)i);
  }
  std::sort(sortedIndices.begin(), sortedIndices.end(),
            [this](int a, int b) { return tiles[a].z < tiles[b].z; });

  // 3. Đổ dữ liệu vào Tensor 1D (Thứ tự NCHW: c * H * W + y * W + x)
  for (int idx : sortedIndices) {
    const auto &t = tiles[idx];
    int x = t.x;
    int y = t.y;
    if (x < 0 || x >= maxW || y < 0 || y >= maxH)
      continue;

    int flatIdx = y * maxW + x;

    // Vì đã sort Z từ dưới lên, thằng nào nằm trên cùng sẽ tự động đè
    // (overwrite) dữ liệu của thằng bên dưới tại cùng tọa độ x, y.

    // C4: Đánh dấu tile tồn tại
    outBuffer[4 * maxW * maxH + flatIdx] = 1.0f;

    // C2: ID loại tile (Chuẩn hóa / 40.0) — khớp Python max_tile_types=40
    outBuffer[2 * maxW * maxH + flatIdx] = (float)t.id / 40.0f;

    // C1: Layer height (z)
    outBuffer[1 * maxW * maxH + flatIdx] = (float)(t.z);

    // C0: Exposed mask (1 = click được, 0 = bị đè)
    outBuffer[0 * maxW * maxH + flatIdx] = isExposed(idx) ? 1.0f : 0.0f;

    // C3: TRAY RADAR
    if (trayCounts.count(t.id)) {
      // 2 trong khay -> 1.0 (Match 3 luôn!), 1 trong khay -> 0.5
      outBuffer[3 * maxW * maxH + flatIdx] =
          (trayCounts[t.id] == 2) ? 1.0f : 0.5f;
    } else {
      outBuffer[3 * maxW * maxH + flatIdx] = 0.0f;
    }
  }
}
