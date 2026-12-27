#pragma once

// Process-wide RNG so simulations and tests can be seeded.
void seedRng(unsigned int seed);
void seedRngFromDevice();

float randFloat(float lo, float hi);
int   randInt(int lo, int hi);
