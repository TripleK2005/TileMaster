#pragma once
#include <cstdint>

struct Tile
{
    uint16_t id{0};
    bool visible{true};
    int x{0};
    int y{0};
    int z{0};
};
