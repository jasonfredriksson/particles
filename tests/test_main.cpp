#include "TestFramework.h"

#include <iostream>

int main() {
    testMath();
    testCli();
    testParticle();
    testEmitter();
    testSystem();

    if (g_failures != 0) {
        std::cerr << g_failures << " / " << g_checks << " checks failed\n";
        return 1;
    }

    std::cout << g_checks << " checks passed\n";
    return 0;
}
