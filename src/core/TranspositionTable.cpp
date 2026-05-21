#include "TranspositionTable.h"

TranspositionTable::TranspositionTable(size_t size) : size_(size) {
    table_.resize(size, {0, false});
}

TranspositionTable::~TranspositionTable() {}

void TranspositionTable::clear() {
    // Fast clear? Or just memset? 
    // Re-allocating might be slower than memset.
    // Actually for 144! states, we might need a large table.
    // Let's keep it simple: fill with 0
    std::fill(table_.begin(), table_.end(), Entry{0, false});
}

void TranspositionTable::add(uint64_t hash) {
    // Simple linear probing or just overwrite?
    // For pure "Visited" check in DFS, we need to KNOW if we visited THIS state.
    // If we have collisions, we might get false positives (pruning valid path).
    // Zobrist collisions are rare (1 in 2^64).
    // Index collision in this table is common if size is small.
    // We used index = hash % size.
    
    size_t idx = hash % size_;
    size_t start = idx;
    
    while (table_[idx].occupied) {
        if (table_[idx].hash == hash) return; // Already present
        idx = (idx + 1) % size_;
        if (idx == start) return; // Table full (should handle better)
    }
    
    table_[idx].hash = hash;
    table_[idx].occupied = true;
}

bool TranspositionTable::contains(uint64_t hash) const {
    size_t idx = hash % size_;
    size_t start = idx;
    
    while (table_[idx].occupied) {
        if (table_[idx].hash == hash) return true;
        idx = (idx + 1) % size_;
        if (idx == start) return false;
    }
    return false;
}
