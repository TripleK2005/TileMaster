#include "BotBrain.h"
#include <iostream>
#include <algorithm>
#include <map>
#include <onnxruntime_cxx_api.h>

// MAX_TILE_TYPES must match Python training (train.py MAX_TILE_TYPES = 40)
static constexpr int MAX_TILE_TYPES = 40;
static constexpr int QUEUE_VEC_SIZE = MAX_TILE_TYPES + 1;  // fill_ratio + per-type
static constexpr int BOARD_W = 32;
static constexpr int BOARD_H = 32;

BotBrain::BotBrain() {
    try {
        Ort::Env* env = new Ort::Env(ORT_LOGGING_LEVEL_WARNING, "BotBrain");
        env_ = static_cast<void*>(env);

        Ort::MemoryInfo* mem = new Ort::MemoryInfo(
            Ort::MemoryInfo::CreateCpu(OrtDeviceAllocator, OrtMemTypeCPU));
        memoryInfo_ = static_cast<void*>(mem);
    } catch (const Ort::Exception& e) {
        std::cerr << "ONNX Init Error: " << e.what() << std::endl;
    }
}

BotBrain::~BotBrain() {
    if (session_)    { delete static_cast<Ort::Session*>(session_);       session_    = nullptr; }
    if (memoryInfo_) { delete static_cast<Ort::MemoryInfo*>(memoryInfo_); memoryInfo_ = nullptr; }
    if (env_)        { delete static_cast<Ort::Env*>(env_);               env_        = nullptr; }
}

bool BotBrain::LoadModel(const std::string& modelPath) {
    if (!env_) return false;
    try {
        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads(1);
        opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
        std::wstring wpath(modelPath.begin(), modelPath.end());
        Ort::Session* session = new Ort::Session(
            *static_cast<Ort::Env*>(env_), wpath.c_str(), opts);
        session_ = static_cast<void*>(session);
        loaded_  = true;
        std::cout << "Loaded ONNX model: " << modelPath << std::endl;
        return true;
    } catch (const Ort::Exception& e) {
        std::cerr << "ONNX Load Error: " << e.what() << std::endl;
        return false;
    }
}

bool BotBrain::IsLoaded() const {
    return loaded_ && session_ != nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Build queue_vec — mirrors Python tile_env._get_state_tensor() queue path:
//    slot 0   : fill_ratio = queue.size() / queueCapacity
//    slot 1..N: per-type count * 0.5, clamped to 1.0
// ─────────────────────────────────────────────────────────────────────────────
static std::vector<float> buildQueueVec(const BoardState& state) {
    std::vector<float> qv(QUEUE_VEC_SIZE, 0.0f);

    // slot 0: fill ratio
    qv[0] = static_cast<float>(state.queue.size()) /
            static_cast<float>(state.queueCapacity);

    // slots 1..MAX_TILE_TYPES: per-type presence
    std::map<int,int> counts;
    for (int id : state.queue) counts[id]++;
    for (auto& [id, cnt] : counts) {
        if (id >= 1 && id <= MAX_TILE_TYPES)
            qv[id] = std::min(1.0f, cnt * 0.5f);
    }
    return qv;
}

// ─────────────────────────────────────────────────────────────────────────────
int BotBrain::GetBestMove(const BoardState& state) {
    if (!IsLoaded()) return -1;

    try {
        // ── 1. Build board tensor ─────────────────────────────────────────────
        std::vector<float> tensorData;
        state.getStateTensor(tensorData, BOARD_W, BOARD_H);

        // ── 2. Build queue vector ─────────────────────────────────────────────
        std::vector<float> queueData = buildQueueVec(state);

        Ort::MemoryInfo* memInfo = static_cast<Ort::MemoryInfo*>(memoryInfo_);

        std::vector<int64_t> boardShape = {1, 5, BOARD_W, BOARD_H};
        Ort::Value boardTensor = Ort::Value::CreateTensor<float>(
            *memInfo, tensorData.data(), tensorData.size(),
            boardShape.data(), boardShape.size());

        std::vector<int64_t> queueShape = {1, QUEUE_VEC_SIZE};
        Ort::Value queueTensor = Ort::Value::CreateTensor<float>(
            *memInfo, queueData.data(), queueData.size(),
            queueShape.data(), queueShape.size());

        // ── 3. Run inference (two inputs) ─────────────────────────────────────
        const char* inputNames[]  = {"input", "queue_vec"};
        const char* outputNames[] = {"output"};

        std::vector<Ort::Value> inputs;
        inputs.push_back(std::move(boardTensor));
        inputs.push_back(std::move(queueTensor));

        Ort::RunOptions runOpts;
        auto outputTensors = static_cast<Ort::Session*>(session_)->Run(
            runOpts,
            inputNames,  inputs.data(), 2,
            outputNames, 1);

        if (outputTensors.empty()) return -1;

        float* outArr  = outputTensors.front().GetTensorMutableData<float>();
        size_t outSize = outputTensors.front()
                         .GetTensorTypeAndShapeInfo().GetElementCount();

        // ── 4. Apply action mask (same as training) ───────────────────────────
        for (int y = 0; y < BOARD_H; y++) {
            for (int x = 0; x < BOARD_W; x++) {
                int flat    = y * BOARD_W + x;
                float exposed = tensorData[0 * BOARD_W * BOARD_H + flat]; // Channel 0
                if (exposed < 0.5f)
                    outArr[flat] -= 100000.0f;
            }
        }

        // ── 5. Argmax → best tile ─────────────────────────────────────────────
        int   bestFlat = 0;
        float bestVal  = -1e18f;
        for (int i = 0; i < (int)outSize; i++) {
            if (outArr[i] > bestVal) { bestVal = outArr[i]; bestFlat = i; }
        }

        int bestX = bestFlat % BOARD_W;
        int bestY = bestFlat / BOARD_W;

        auto legalMoves = state.getLegalMoves();
        if (legalMoves.empty()) return -1;

        // Match by (x, y) position
        int bestMove = -1;
        for (int idx : legalMoves) {
            if (state.tiles[idx].x == bestX && state.tiles[idx].y == bestY) {
                bestMove = idx;
                break;
            }
        }

        // Fallback: highest Q-value among legal moves
        if (bestMove == -1) {
            float fallbackBest = -1e18f;
            for (int idx : legalMoves) {
                int flat = state.tiles[idx].y * BOARD_W + state.tiles[idx].x;
                if (flat < (int)outSize && outArr[flat] > fallbackBest) {
                    fallbackBest = outArr[flat];
                    bestMove     = idx;
                }
            }
        }

        return bestMove;

    } catch (const Ort::Exception& e) {
        std::cerr << "ONNX Inference Error: " << e.what() << std::endl;
        return -1;
    }
}
