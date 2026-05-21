#pragma once
#include <chrono>

class Timer
{
public:
    Timer() { reset(); }
    void reset() { start_ = clock::now(); }
    double elapsedMs() const
    {
        return std::chrono::duration<double, std::milli>(clock::now() - start_).count();
    }

private:
    using clock = std::chrono::steady_clock;
    clock::time_point start_;
};
