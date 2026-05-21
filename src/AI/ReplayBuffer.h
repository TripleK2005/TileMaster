#pragma once
#include <vector>

struct ReplayStep
{
    int x{};
    int y{};
};

class ReplayBuffer
{
public:
    void push(ReplayStep s) { steps_.push_back(s); }
    void clear() { steps_.clear(); }
    const std::vector<ReplayStep> &steps() const { return steps_; }

private:
    std::vector<ReplayStep> steps_;
};