#include "LevelGenerator.h"
#include "util/Random.h"
#include <algorithm>
#include <cmath>

Board LevelGenerator::generate(int width, int height, int layers, uint64_t seed)
{
    Random rng(seed ? seed : 1337);
    Board b(width, height, layers);
    auto &tiles = const_cast<std::vector<Tile> &>(b.tiles());

    // 1. Determine visibility - Ellipse/Oval shape (Tile Master style)
    std::vector<Tile *> activeTiles;

    int idx = 0;
    for (int z = 0; z < layers; ++z)
    {
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                Tile &t = tiles[idx++];
                t.x = x;
                t.y = y;
                t.z = z;
                t.id = 0;
                t.visible = false;

                // Rectangular shape with rounded corners (like Tile Master)
                // Layer 0: full width, Layer N: smaller
                int margin = 1 + z; // Shrink with layer

                bool inRect = (x >= margin && x < width - margin &&
                               y >= margin && y < height - margin);

                // For rounded corners at edges, apply slight randomness near boundaries
                if (inRect)
                {
                    // Near corners? Add randomness for softer edge
                    int distFromEdgeX = std::min(x - margin, width - margin - 1 - x);
                    int distFromEdgeY = std::min(y - margin, height - margin - 1 - y);

                    bool keepTile = true;
                    if ((distFromEdgeX <= 1 || distFromEdgeY <= 1) && z > 0)
                    {
                        // Near corner on higher layers: 30% chance to skip for rounding
                        keepTile = rng.float01() > 0.3f;
                    }

                    if (keepTile)
                    {
                        t.visible = true;
                        activeTiles.push_back(&t);
                    }
                }
            }
        }
    }

    // 2. Adjust count to be multiple of 3
    while (activeTiles.size() % 3 != 0 && !activeTiles.empty())
    {
        // Find highest Z
        int maxZ = -1;
        for (const auto *t : activeTiles)
        {
            if (t->z > maxZ)
                maxZ = t->z;
        }

        // Collect indices at maxZ
        std::vector<int> candidates;
        for (int i = 0; i < (int)activeTiles.size(); ++i)
        {
            if (activeTiles[i]->z == maxZ)
                candidates.push_back(i);
        }

        if (candidates.empty())
            break;

        // Remove random candidate
        int pickIdx = rng.intInRange(0, (int)candidates.size() - 1);
        int tileIdx = candidates[pickIdx];
        activeTiles[tileIdx]->visible = false;
        activeTiles.erase(activeTiles.begin() + tileIdx);
    }

    // 3. Assign IDs
    int totalActive = (int)activeTiles.size();
    if (totalActive == 0)
        return b;

    std::vector<uint16_t> ids;
    int numTypes = std::max(1, totalActive / 3);

    // Create triplets
    for (int i = 0; i < totalActive / 3; ++i)
    {
        uint16_t id = static_cast<uint16_t>(1 + (i % numTypes));
        ids.push_back(id);
        ids.push_back(id);
        ids.push_back(id);
    }

    // Shuffle
    for (size_t i = ids.size() - 1; i > 0; --i)
    {
        size_t j = rng.intInRange(0, static_cast<int>(i));
        std::swap(ids[i], ids[j]);
    }

    // Assign IDs
    for (size_t i = 0; i < activeTiles.size(); ++i)
    {
        activeTiles[i]->id = ids[i];
    }

    // 4. Simple solvability check
    bool isSolvable = true;
    for (int checkZ = 0; checkZ < layers; ++checkZ)
    {
        int exposedCount = 0;
        for (const auto *t : activeTiles)
        {
            if (t->z != checkZ)
                continue;

            bool blocked = false;
            for (const auto *upper : activeTiles)
            {
                if (upper->z == checkZ + 1 && upper->x == t->x && upper->y == t->y)
                {
                    blocked = true;
                    break;
                }
            }
            if (!blocked)
                exposedCount++;
        }

        if (exposedCount == 0)
        {
            isSolvable = false;
            break;
        }
    }

    if (!isSolvable)
    {
        printf("WARNING: Generated level may not be fully solvable\n");
    }

    return b;
}
