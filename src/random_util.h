// random_util.h
// A small helper used by the shuffle functions of all structures.
#pragma once
#include <random>

// Returns a random number from 0 to n-1 (n must be greater than 0).
// uniform_int_distribution gives every number the same chance, so the
// Fisher-Yates shuffle is fair (no "modulo bias").
inline int randomBelow(std::mt19937& rng, int n) {
    std::uniform_int_distribution<int> dist(0, n - 1);
    return dist(rng);
}
