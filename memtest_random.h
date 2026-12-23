#pragma once
#include <cstdint>
#include <random>

inline std::mt19937_64 make_memtest_rng(uint64_t seed, unsigned int device)
{
    // Seed all 64 bits and separate device streams.
    std::seed_seq seq{static_cast<uint32_t>(seed), static_cast<uint32_t>(seed >> 32),
                      device};
    return std::mt19937_64(seq);
}

inline uint64_t random_memtest_seed()
{
    std::random_device rd;
    return (uint64_t(rd()) << 32) | uint64_t(rd());
}
