#pragma once
#include "BoardState.h"
#include <vector>

class ReverseLevelGenerator {
public:
    // Generate a solvable board with 'numTriplets' sets of tiles.
    // baseRadius controls the footprint size: Easy=6, Medium=10, Hard=12
    static BoardState generate(int width, int height, int numTriplets, uint64_t seed, int baseRadius = 10);
};
