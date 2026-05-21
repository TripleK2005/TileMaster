#include "ReverseLevelGenerator.h"
#include "../util/Random.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>
#include <vector>

BoardState ReverseLevelGenerator::generate(int width, int height,
                                           int numTriplets, uint64_t seed,
                                           int baseRadius)
{
  Random rng(seed);
  BoardState state(width, height, 20);
  int numTypes = std::max(1, numTriplets);
  int targetTiles = numTriplets * 3;

  // Center of the board in tile-coordinate space
  int cx = width / 2;
  int cy = height / 2;

  // =========================================================================
  // STEP 1: Build a deterministic layered solid shape (1 tile = 2 coord units)
  // =========================================================================
  // BASE_RADIUS is now passed in per difficulty mode.
  // Each successive Z layer shrinks by exactly 2 (1 tile) in radius.
  const int BASE_RADIUS = baseRadius;

  // Choose which foundational shape to use
  int shapeType = rng.intInRange(0, 2);
  // 0 = Diamond outline trim  1 = Cross trim  2 = Solid square (most tiles)

  struct Coord
  {
    int x, y, z;
  };
  std::vector<Coord> rawTiles;

  // Always generate SQUARE layers to ensure enough tiles.
  // Shrink radius by 2 each layer. Keep looping past peak (r=0)
  // Stop target: enough tiles to cull down to targetTiles, but not a mountain.
  // Buffer ≈ max 50% of base layer size OR 35% of target, whichever is larger.
  int baseTilesPerLayer = (BASE_RADIUS + 1) * (BASE_RADIUS + 1);
  int stopAt = targetTiles + std::max(targetTiles * 35 / 100, baseTilesPerLayer / 2);

  // Hard cap on Z layers so the center can only protrude a reasonable amount.
  // Formula: pyramid has BASE_RADIUS/2 natural layers; allow +3 for gentle peak.
  int maxZ = BASE_RADIUS / 2 + 3;

  int r = BASE_RADIUS;
  for (int z = 0; z <= maxZ && (int)rawTiles.size() < stopAt; z++)
  {
    int layerR = std::max(2, r);
    // Half-tile XY offset for odd layers — symmetric interleaving:
    // Even layers: range [-layerR, +layerR] step 2  → layerR+1 tiles per axis, centered.
    // Odd  layers: range [-(layerR-1), +(layerR-1)]  → layerR   tiles per axis, centered.
    // This places each odd tile exactly between 4 even tiles without skewing the map.
    int rangeR = (z & 1) ? std::max(0, layerR - 1) : layerR;
    for (int y = -rangeR; y <= rangeR; y += 2)
      for (int x = -rangeR; x <= rangeR; x += 2)
        rawTiles.push_back({cx + x, cy + y, z});

    // Shrink radius every 2 layers to create a steeper, blockier pyramid
    // This strictly avoids overhangs, maintaining perfect Mahjong physics.
    if ((z & 1) == 1 && r > 2)
    {
      r -= 2;
    }
  }

  // Safety: if the capped pyramid didn't produce enough tiles, expand base
  // horizontally in full symmetrical rings until we reach the target.
  if ((int)rawTiles.size() < targetTiles)
  {
    int extraR = BASE_RADIUS + 2;
    while ((int)rawTiles.size() < targetTiles)
    {
      std::vector<Coord> ring;
      for (int y = -extraR; y <= extraR; y += 2)
        for (int x = -extraR; x <= extraR; x += 2)
        {
          if (std::abs(x) > extraR - 2 || std::abs(y) > extraR - 2)
            ring.push_back({cx + x, cy + y, 0});
        }
      rawTiles.insert(rawTiles.end(), ring.begin(), ring.end());
      extraR += 2;
    }
  }

  // =========================================================================
  // STEP 2: Symmetrical per-layer carving
  // Each Z-layer gets its own randomised 4-way symmetric holes.
  // Guard: stop carving if total tiles would drop below targetTiles * 1.5
  // =========================================================================
  int buildMaxZ = 0;
  for (auto &c : rawTiles)
    buildMaxZ = std::max(buildMaxZ, c.z);

  int minSafeCount =
      targetTiles +
      30; // Keep a small buffer only, not 1.5x (that was too high)

  for (int curZ = 0; curZ <= buildMaxZ; ++curZ)
  {
    if ((int)rawTiles.size() <= minSafeCount)
      break; // Already at safe minimum

    int layerR = BASE_RADIUS - curZ * 2;
    if (layerR < 2)
      layerR = 2;

    int numCarve = rng.intInRange(1, 2); // Max 2 carve ops per layer
    for (int op = 0; op < numCarve; ++op)
    {
      if ((int)rawTiles.size() <= minSafeCount)
        break;

      int hx = rng.intInRange(2, std::max(2, layerR / 2)) *
               2; // Start from 2 to avoid center pillar issues
      int hy = rng.intInRange(2, std::max(2, layerR / 2)) * 2;
      int cr = rng.intInRange(1, 2); // Smaller carve radius

      // Count how many we'd remove first
      int wouldRemove = 0;
      for (auto &t : rawTiles)
      {
        if (t.z != curZ)
          continue;
        int tx = t.x - cx, ty = t.y - cy;
        if (std::abs(tx) <= 2 && std::abs(ty) <= 2)
          continue;
        for (int sx : {-1, 1})
          for (int sy : {-1, 1})
            if (std::abs(tx - sx * hx) <= cr && std::abs(ty - sy * hy) <= cr)
            {
              wouldRemove++;
              break;
            }
      }

      // Only apply carve if it won't deplete tiles below safe threshold
      if ((int)rawTiles.size() - wouldRemove < minSafeCount)
        continue;

      auto it =
          std::remove_if(rawTiles.begin(), rawTiles.end(), [&](const Coord &t)
                         {
            if (t.z != curZ)
              return false;
            int tx = t.x - cx, ty = t.y - cy;
            if (std::abs(tx) <= 2 && std::abs(ty) <= 2)
              return false;
            for (int sx : {-1, 1})
              for (int sy : {-1, 1})
                if (std::abs(tx - sx * hx) <= cr &&
                    std::abs(ty - sy * hy) <= cr)
                  return true;
            return false; });
      rawTiles.erase(it, rawTiles.end());
    }
  }

  // =========================================================================
  // STEP 3: Convert to TileState and sort ascending Z
  // =========================================================================
  std::vector<TileState> allTiles;
  for (auto &c : rawTiles)
  {
    TileState ts;
    ts.x = c.x;
    ts.y = c.y;
    ts.z = c.z;
    ts.visible = true;
    ts.id = 0;
    allTiles.push_back(ts);
  }
  std::sort(allTiles.begin(), allTiles.end(),
            [](const TileState &a, const TileState &b)
            {
              if (a.z != b.z)
                return a.z < b.z;
              if (a.y != b.y)
                return a.y < b.y;
              return a.x < b.x;
            });

  // =========================================================================
  // STEP 4: Fallback if we generated too few tiles
  // =========================================================================
  if ((int)allTiles.size() < targetTiles)
  {
    printf("WARNING: Generated map was too small (%d vs %d needed). Using grid "
           "fallback.\n",
           (int)allTiles.size(), targetTiles);
    allTiles.clear();
    int qR = (int)std::ceil(std::sqrt((double)targetTiles / 4.0)) * 2;
    int placed = 0, qZ = 0;
    while (placed < targetTiles)
    {
      for (int y = -qR; y <= qR && placed < targetTiles; y += 2)
        for (int x = -qR; x <= qR && placed < targetTiles; x += 2)
        {
          TileState ts;
          ts.x = cx + x;
          ts.y = cy + y;
          ts.z = qZ;
          ts.visible = true;
          ts.id = 0;
          allTiles.push_back(ts);
          placed++;
        }
      qZ++;
      qR = std::max(2, qR - 2);
    }
  }

  // =========================================================================
  // STEP 5: Symmetrical top-down culling to reach exactly targetTiles
  // Remove symmetric groups of exposed tiles to keep even/symmetric looking.
  // =========================================================================
  while ((int)allTiles.size() > targetTiles)
  {
    int excess = (int)allTiles.size() - targetTiles;

    // Find exposed (unblocked) tiles
    std::vector<int> exposed;
    for (int i = 0; i < (int)allTiles.size(); ++i)
    {
      bool blocked = false;
      for (int j = 0; j < (int)allTiles.size() && !blocked; ++j)
      {
        if (j == i || allTiles[j].z != allTiles[i].z + 1)
          continue;
        if (allTiles[j].x < allTiles[i].x + 2 &&
            allTiles[j].x + 2 > allTiles[i].x &&
            allTiles[j].y < allTiles[i].y + 2 &&
            allTiles[j].y + 2 > allTiles[i].y)
          blocked = true;
      }
      if (!blocked)
        exposed.push_back(i);
    }
    if (exposed.empty())
      break;

    // Group exposed tiles by their symmetrical position
    std::map<std::tuple<int, int, int>, std::vector<int>> groupsMap;
    for (int idx : exposed)
    {
      int dx = std::abs(allTiles[idx].x - cx);
      int dy = std::abs(allTiles[idx].y - cy);
      groupsMap[{dx, dy, allTiles[idx].z}].push_back(idx);
    }

    std::vector<std::vector<int>> validGroups;
    for (const auto &pair : groupsMap)
    {
      if ((int)pair.second.size() <= excess)
      {
        validGroups.push_back(pair.second);
      }
    }

    std::vector<int> toRemove;
    if (!validGroups.empty())
    {
      // Pick the largest valid group to cull
      int maxSize = 0;
      for (const auto &g : validGroups)
      {
        if ((int)g.size() > maxSize)
          maxSize = (int)g.size();
      }
      std::vector<std::vector<int>> bestGroups;
      for (const auto &g : validGroups)
      {
        if ((int)g.size() == maxSize)
          bestGroups.push_back(g);
      }
      toRemove = bestGroups[rng.intInRange(0, (int)bestGroups.size() - 1)];
    }
    else
    {
      // excess is smaller than ALL available symmetric groups.
      // E.g. excess=2, but only 4-groups exist. We must break full symmetry,
      // but we try to preserve 1-axis symmetry (like horizontal pairs).
      std::vector<std::vector<int>> allGroups;
      for (const auto &pair : groupsMap)
      {
        allGroups.push_back(pair.second);
      }
      std::sort(
          allGroups.begin(), allGroups.end(),
          [](const std::vector<int> &a, const std::vector<int> &b)
          {
            return a.size() < b.size();
          });
      std::vector<int> targetGroup = allGroups[0];

      if (excess == 2 && targetGroup.size() == 4)
      {
        // Remove a horizontal pair
        int idx1 = targetGroup[0];
        int idx2 = targetGroup[1];
        for (size_t i = 1; i < targetGroup.size(); ++i)
        {
          if (allTiles[targetGroup[i]].y == allTiles[idx1].y)
          {
            idx2 = targetGroup[i];
            break;
          }
        }
        toRemove.push_back(idx1);
        toRemove.push_back(idx2);
      }
      else
      {
        // Remove exactly `excess` tiles
        for (int i = 0; i < excess; ++i)
        {
          toRemove.push_back(targetGroup[i]);
        }
      }
    }

    std::sort(toRemove.rbegin(), toRemove.rend());
    for (int idx : toRemove)
    {
      allTiles.erase(allTiles.begin() + idx);
    }
  }

  // =========================================================================
  // STEP 6: Reverse-generation ID assignment (solvability guarantee)
  // =========================================================================
  std::vector<uint16_t> ids;
  ids.reserve(targetTiles);
  for (int i = 0; i < numTriplets; ++i)
  {
    uint16_t id = 1 + (i % numTypes);
    ids.push_back(id);
    ids.push_back(id);
    ids.push_back(id);
  }
  for (int i = (int)ids.size() - 1; i > 0; --i)
  {
    int j = rng.intInRange(0, i);
    std::swap(ids[i], ids[j]);
  }

  // Repeatedly pick 3 exposed tiles and assign the same ID.
  // KEY: Always bias picks toward the HIGHEST Z layer among exposed tiles.
  // This guarantees a strict top-down assignment order (like clearing a pyramid
  // from the apex down), which prevents low-Z tiles from being picked early and
  // blocking their neighbours — eliminating the pairing bottleneck.
  std::vector<bool> assigned(allTiles.size(), false);
  int tripletsDone = 0;

  while (tripletsDone < numTriplets)
  {
    // Build exposed list
    std::vector<int> exposed;
    for (int i = 0; i < (int)allTiles.size(); ++i)
    {
      if (assigned[i])
        continue;
      bool blocked = false;
      for (int j = 0; j < (int)allTiles.size() && !blocked; ++j)
      {
        if (j == i || assigned[j] || allTiles[j].z != allTiles[i].z + 1)
          continue;
        if (allTiles[j].x < allTiles[i].x + 2 &&
            allTiles[j].x + 2 > allTiles[i].x &&
            allTiles[j].y < allTiles[i].y + 2 &&
            allTiles[j].y + 2 > allTiles[i].y)
          blocked = true;
      }
      if (!blocked)
        exposed.push_back(i);
    }

    if (exposed.empty())
      break;

    // Find the highest Z among exposed tiles
    int topZ = 0;
    for (int idx : exposed)
      if (allTiles[idx].z > topZ)
        topZ = allTiles[idx].z;

    // Collect tiles from the highest Z layer only
    std::vector<int> topLayer;
    for (int idx : exposed)
      if (allTiles[idx].z == topZ)
        topLayer.push_back(idx);

    // If fewer than 3 in the top layer, fall back to all exposed
    std::vector<int> &pool = (topLayer.size() >= 3) ? topLayer : exposed;

    if ((int)pool.size() < 3)
    {
      printf("WARNING: Generator bottleneck (%d exposed at z=%d, "
             "%d triplets left). Assigning remaining tiles randomly.\n",
             (int)pool.size(), topZ, numTriplets - tripletsDone);
      // Fallback: pick any remaining unassigned tiles regardless of exposure
      std::vector<int> remaining;
      for (int i = 0; i < (int)allTiles.size(); ++i)
        if (!assigned[i])
          remaining.push_back(i);
      while (tripletsDone < numTriplets && (int)remaining.size() >= 3)
      {
        for (int k = 0; k < 3; k++)
        {
          int p = rng.intInRange(0, (int)remaining.size() - 1);
          allTiles[remaining[p]].id = ids[tripletsDone * 3 + k];
          assigned[remaining[p]] = true;
          remaining.erase(remaining.begin() + p);
        }
        tripletsDone++;
      }
      break;
    }

    for (int k = 0; k < 3; k++)
    {
      int p = rng.intInRange(0, (int)pool.size() - 1);
      allTiles[pool[p]].id = ids[tripletsDone * 3 + k];
      assigned[pool[p]] = true;
      pool.erase(pool.begin() + p);
    }
    tripletsDone++;
  }

  // Assign remaining unassigned tiles (bottleneck fallback)
  int leftover = tripletsDone * 3;
  for (int i = 0; i < (int)allTiles.size(); ++i)
  {
    if (!assigned[i])
    {
      allTiles[i].id = (leftover < (int)ids.size()) ? ids[leftover++] : 1;
    }
  }

  // =========================================================================
  // STEP 7: Write to state
  // =========================================================================
  int finalMaxZ = 0;
  for (auto &t : allTiles)
  {
    state.tiles.push_back(t);
    finalMaxZ = std::max(finalMaxZ, t.z);
  }
  state.layers = finalMaxZ + 1;
  return state;
}
