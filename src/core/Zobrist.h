#pragma once
#include <cstdint>
#include <vector>
#include "BoardState.h"

class Zobrist {
public:
    static void init();

    // Get signature for a tile at 'index' being visible
    static uint64_t getTileSignature(int tileIndex);

    // Get signature for a tile 'id' being in queue 'slot'
    static uint64_t getQueueSignature(int slot, int tileId);

    // Compute full hash from scratch
    static uint64_t compute(const BoardState& state);
};
