#include "Random.h"

#include <algorithm>
#include <random>

namespace {
std::mt19937& engine() {
    static std::mt19937 gen{std::random_device{}()};
    return gen;
}
}

void seedRng(unsigned int seed) {
    engine().seed(seed);
}

void seedRngFromDevice() {
    engine().seed(std::random_device{}());
}

float randFloat(float lo, float hi) {
    if (hi < lo) std::swap(lo, hi);
    return std::uniform_real_distribution<float>(lo, hi)(engine());
}

int randInt(int lo, int hi) {
    if (hi < lo) std::swap(lo, hi);
    return std::uniform_int_distribution<int>(lo, hi)(engine());
}
