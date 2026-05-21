#pragma once
#include <cstddef>
#include <functional>

inline void hash_combine(std::size_t &seed) {}

template <typename T, typename... Rest>
inline void hash_combine(std::size_t &seed, const T &v, const Rest &...rest)
{
    std::hash<T> hasher;
    seed ^= hasher(v) + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2);
    if constexpr (sizeof...(rest) > 0)
    {
        hash_combine(seed, rest...);
    }
}
