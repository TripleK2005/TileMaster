#pragma once
#include "Board.h"
#include <cstdint>

class LevelGenerator
{
public:
    static Board generate(int width, int height, int layers, uint64_t seed = 0);
};
