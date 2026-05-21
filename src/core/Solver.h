#pragma once
#include "BoardState.h"
#include <vector>

struct SolverResult {
    bool solvable;
    std::vector<int> solutionPath; // Indices of tiles to click
    int nodesExplored;
    double timeMs;
    
    // Phase 3 Metrics
    int maxDepth;
    int deadEnds;
    float avgBranching;
};

class Solver {
public:
    // Fast check (DFS) - Just finds ANY solution
    static SolverResult isSolvable(const BoardState& startState);
    
    // Optimal check (BFS) - Finds shortest solution (Phase 3?)
    static SolverResult getBestMove(const BoardState& startState);
};