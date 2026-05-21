#pragma once
#include <vector>
#include <cstdint>
#include <algorithm>

struct TileState {
    int id;
    int x, y, z;
    bool visible;
    
    // For sorting/searching optimization
    bool operator==(const TileState& other) const {
        return id == other.id && x == other.x && y == other.y && z == other.z && visible == other.visible;
    }
};

struct BoardState {
    int width, height, layers;
    std::vector<TileState> tiles;
    std::vector<int> queue; // Holds IDs of tiles in queue
    int queueCapacity = 8; // Increased to 8 as requested
    int score = 0;
    
    // Hash for Zobrist (Phase 2 optimization)
    uint64_t zHash = 0;
    
    void computeInitialHash();
    
    // AI Tensor Encoding (5 Channels x maxW x maxH)
    void getStateTensor(std::vector<float>& outBuffer, int maxW = 32, int maxH = 32) const;

    BoardState() = default;
    BoardState(int w, int h, int l) : width(w), height(h), layers(l) {}

    // Core Logic
    std::vector<int> getLegalMoves() const;
    int applyMove(int tileIndex);
    bool isWin() const;
    bool isLose() const;
    bool isExposed(int tileIndex) const;
    
    // Helper to find index by coordinate (slow, use for setup only)
    int getTileIndex(int x, int y, int z) const;
};
