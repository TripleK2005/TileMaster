#pragma once
#include "core/State.h"

class HeuristicAI
{
public:
    explicit HeuristicAI(const State &s) : state_(s) {}
    int evaluate() const { return 0; }

private:
    State state_;
};