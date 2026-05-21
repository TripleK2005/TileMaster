#include "Solver.h"
#include "TranspositionTable.h"
#include <chrono>

// DFS Recursive helper
static bool dfs(BoardState& state, TranspositionTable& visited, std::vector<int>& path, SolverResult& res, int depth) {
    res.nodesExplored++;
    if (depth > res.maxDepth) res.maxDepth = depth;
    
    // Check Win/Lose
    if (state.isWin()) return true;
    if (state.isLose()) {
        res.deadEnds++;
        return false;
    }
    
    // Pruning
    if (visited.contains(state.zHash)) return false;
    visited.add(state.zHash);
    
    // Get Moves
    std::vector<int> moves = state.getLegalMoves();
    res.avgBranching += moves.size(); // We will divide by nodesExplored later
    
    if (moves.empty()) {
        res.deadEnds++;
        return false;
    }
    
    // Heuristic: Prefer moves that create matches?
    // For simple solvability, order doesn't strictly matter, but matching is better.
    // For now simple iteration.
    
    for (int move : moves) {
        // Clone state (Optimization: Implement Undo later)
        BoardState nextState = state; // Default copy constructor
        nextState.applyMove(move);
        
        path.push_back(move);
        if (dfs(nextState, visited, path, res, depth + 1)) {
            return true;
        }
        path.pop_back();
    }
    
    return false;
}

SolverResult Solver::isSolvable(const BoardState& startState) {
    SolverResult result;
    result.nodesExplored = 0;
    result.maxDepth = 0;
    result.deadEnds = 0;
    result.avgBranching = 0;
    result.solvable = false;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // Copy start state to ensure we can modify if needed (though we pass by value likely)
    BoardState state = startState;
    
    // Avg game depth ~50-100 moves? State space is huge.
    // 2^20 table size ~ 1M entries -> 16MB RAM
    TranspositionTable visited(1024 * 1024); // 1M slots
    
    result.solvable = dfs(state, visited, result.solutionPath, result, 0);
    
    if (result.nodesExplored > 0) {
        result.avgBranching /= result.nodesExplored;
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    result.timeMs = std::chrono::duration<double, std::milli>(end - start).count();
    
    return result;
}

SolverResult Solver::getBestMove(const BoardState& startState) {
    // For Phase 2, we reuse the DFS solver to find *any* valid solution.
    // The first move of that solution is a valid "Best Move" (Hint).
    // In future phases, we can upgrade this to BFS for shortest path.
    
    SolverResult res = isSolvable(startState);
    if (!res.solvable || res.solutionPath.empty()) {
        res.solvable = false;
        return res;
    }
    
    // The solution path contains the full sequence. 
    // We only need the first move for a hint.
    // We can strip the rest if we want, or keep it.
    // Let's keep it so the UI can highlight the whole chain if it wants.
    return res;
}
