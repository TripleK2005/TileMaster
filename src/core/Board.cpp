#include "Board.h"

Board::Board(int w, int h, int layers) { resize(w, h, layers); }

void Board::resize(int w, int h, int layers)
{
    width_ = w;
    height_ = h;
    layers_ = layers;
    tiles_.clear();
    tiles_.resize(static_cast<size_t>(w * h * layers));
}

Tile *Board::get(int x, int y, int z)
{
    if (x < 0 || y < 0 || z < 0 || x >= width_ || y >= height_ || z >= layers_)
        return nullptr;
    size_t idx = static_cast<size_t>((z * height_ + y) * width_ + x);
    return &tiles_[idx];
}

const Tile *Board::get(int x, int y, int z) const
{
    if (x < 0 || y < 0 || z < 0 || x >= width_ || y >= height_ || z >= layers_)
        return nullptr;
    size_t idx = static_cast<size_t>((z * height_ + y) * width_ + x);
    return &tiles_[idx];
}

bool Board::isExposed(int x, int y, int z) const
{
    const Tile *t = get(x, y, z);
    if (!t || !t->visible)
        return false;
    // Check if any tile directly above blocks this one
    for (int dz = z + 1; dz < layers_; ++dz)
    {
        const Tile *above = get(x, y, dz);
        if (above && above->visible)
            return false;
    }
    return true;
}
