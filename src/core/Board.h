#pragma once
#include <vector>
#include "Tile.h"

class Board
{
public:
    Board(int w = 0, int h = 0, int layers = 1);
    void resize(int w, int h, int layers);
    int width() const { return width_; }
    int height() const { return height_; }
    int layers() const { return layers_; }
    const std::vector<Tile> &tiles() const { return tiles_; }
    Tile *get(int x, int y, int z);
    const Tile *get(int x, int y, int z) const;
    bool isExposed(int x, int y, int z) const;

private:
    int width_{};
    int height_{};
    int layers_{};
    std::vector<Tile> tiles_;
};
