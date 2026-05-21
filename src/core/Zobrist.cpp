#include "Zobrist.h"
#include <random>

static constexpr int MAX_TILES = 2048;
static constexpr int MAX_QUEUE_SLOTS = 8;
static constexpr int MAX_TILE_IDS = 128;

static uint64_t g_tileSigs[MAX_TILES];
static uint64_t g_queueSigs[MAX_QUEUE_SLOTS][MAX_TILE_IDS];
static bool g_initialized = false;

void Zobrist::init() {
    if (g_initialized) return;
    
    std::mt19937_64 rng(123456789ULL); // Fixed seed for determinism
    
    for (int i = 0; i < MAX_TILES; ++i) {
        g_tileSigs[i] = rng();
    }
    
    for (int s = 0; s < MAX_QUEUE_SLOTS; ++s) {
        for (int id = 0; id < MAX_TILE_IDS; ++id) {
            g_queueSigs[s][id] = rng();
        }
    }
    
    g_initialized = true;
}

uint64_t Zobrist::getTileSignature(int tileIndex) {
    if (tileIndex < 0 || tileIndex >= MAX_TILES) return 0;
    return g_tileSigs[tileIndex];
}

uint64_t Zobrist::getQueueSignature(int slot, int tileId) {
    if (slot < 0 || slot >= MAX_QUEUE_SLOTS) return 0;
    if (tileId < 0 || tileId >= MAX_TILE_IDS) return 0;
    return g_queueSigs[slot][tileId];
}

uint64_t Zobrist::compute(const BoardState& state) {
    uint64_t h = 0;
    
    // Hash visible tiles
    for (int i = 0; i < (int)state.tiles.size(); ++i) {
        if (state.tiles[i].visible) {
            h ^= getTileSignature(i);
        }
    }
    
    // Hash queue
    for (int i = 0; i < (int)state.queue.size(); ++i) {
        h ^= getQueueSignature(i, state.queue[i]);
    }
    
    return h;
}
