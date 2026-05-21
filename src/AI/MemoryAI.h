#pragma once
#include <vector>
#include "core/Tile.h"

class MemoryAI
{
public:
    void remember(const Tile &t) { memory_.push_back(t); }
    void clear() { memory_.clear(); }

private:
    std::vector<Tile> memory_;
};