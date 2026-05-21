#pragma once
#include <random>
#include <cstdint>

class Random
{
public:
    Random() : rng_(std::random_device{}()) {}
    explicit Random(uint64_t seed) : rng_(seed) {}

    int intInRange(int minVal, int maxVal)
    {
        std::uniform_int_distribution<int> dist(minVal, maxVal);
        return dist(rng_);
    }
    float float01()
    {
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        return dist(rng_);
    }
    float floatInRange(float minVal, float maxVal)
    {
        std::uniform_real_distribution<float> dist(minVal, maxVal);
        return dist(rng_);
    }

private:
    std::mt19937_64 rng_;
};
