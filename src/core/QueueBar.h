#pragma once
#include <vector>
#include "Tile.h"

class QueueBar
{
public:
    QueueBar() { capacity_ = 7; }
    void push(const Tile &t);
    bool full() const;
    void clear();
    const std::vector<Tile> &items() const { return items_; }
    int capacity() const { return capacity_; }

private:
    void checkAndClearMatches();
    std::vector<Tile> items_;
    int capacity_{7};
};