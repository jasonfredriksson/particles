#pragma once

#include "Particle.h"

enum class EmitterType {
    Point,
    Ring,
    Line,
    Burst,
    Vortex,
    COUNT
};

enum class ColorPalette {
    NeonCyan,
    PlasmaFire,
    ElectricPurple,
    MatrixGreen,
    Rainbow,
    COUNT
};

enum class PhysicsMode {
    Normal,  // gravity
    ZeroG,
    Repel,
    Swirl,
    COUNT
};

const char* emitterName(EmitterType t);
const char* paletteName(ColorPalette p);
const char* physicsName(PhysicsMode m);
float paletteBaseHue(ColorPalette p);
float paletteHueRange(ColorPalette p);

class Emitter {
public:
    sf::Vector2f position;
    EmitterType  type           = EmitterType::Point;
    ColorPalette palette        = ColorPalette::NeonCyan;
    PhysicsMode  physics        = PhysicsMode::Normal;
    float        emitRate       = 200.f;
    float        particleLife   = 2.5f;
    float        speed          = 200.f;
    float        spread         = 360.f;   // Point emission angle in degrees
    float        baseSize       = 3.5f;
    float        ringRadius     = 80.f;
    float        lineLength     = 300.f;
    float        burstCooldown  = 0.5f;
    float        vortexStrength = 300.f;

    Emitter() = default;
    Emitter(sf::Vector2f pos, EmitterType t) : position(pos), type(t) {}

    Particle spawn() const;
    void applyPhysics(Particle& p) const;
};
