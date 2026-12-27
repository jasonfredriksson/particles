#pragma once

#include <cmath>
#include <iostream>
#include <string>

inline int g_failures = 0;
inline int g_checks = 0;

inline void check(bool condition, const char* expr, const char* file, int line) {
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cerr << file << ":" << line << " CHECK failed: " << expr << "\n";
    }
}

inline void checkNear(float actual, float expected, float eps,
                      const char* expr, const char* file, int line) {
    ++g_checks;
    if (std::fabs(actual - expected) > eps) {
        ++g_failures;
        std::cerr << file << ":" << line << " CHECK_NEAR failed: " << expr
                  << " actual=" << actual << " expected=" << expected << "\n";
    }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, eps) \
    checkNear((actual), (expected), (eps), #actual " ~= " #expected, __FILE__, __LINE__)

void testMath();
void testCli();
void testParticle();
void testEmitter();
void testSystem();
