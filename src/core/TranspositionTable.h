#pragma once
#include <cstdint>
#include <vector>

// Simple hash map for visited states
// Uses fixed size to avoid allocations during search
class TranspositionTable {
public:
    TranspositionTable(size_t size);
    ~TranspositionTable();

    void add(uint64_t hash);
    bool contains(uint64_t hash) const;
    void clear();

private:
    struct Entry {
        uint64_t hash;
        bool occupied;
    };
    
    std::vector<Entry> table_;
    size_t size_;
};
