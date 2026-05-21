#pragma once
#include <string>
#include <vector>
#include <memory>
// #include <onnxruntime_cxx_api.h> // Will include when available
// Forward declaration to bypass include errors before build
namespace Ort {
    struct Env;
    struct Session;
    struct MemoryInfo;
}

#include "core/BoardState.h"

class BotBrain {
public:
    BotBrain();
    ~BotBrain();

    bool LoadModel(const std::string& modelPath);
    int GetBestMove(const BoardState& state);
    bool IsLoaded() const;

private:
    void* env_{nullptr}; // using void* to isolate Ort types from headers if needed
    void* session_{nullptr};
    void* memoryInfo_{nullptr};
    bool loaded_{false};
};
