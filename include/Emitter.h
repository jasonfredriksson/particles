#pragma once
#include "Particle.h"
#include <vector>
#include <string>
#include <functional>

// ─── Emitter Type Enum ─────────────────────────────────────────────────────────
enum class EmitterType {
    Point,
    Ring,
    Line,
    Burst,
    Vortex,
    COUNT
};

inline const char* emitterName(EmitterType t) {
    switch (t) {
        case EmitterType::Point:  return "Point";
        case EmitterType::Ring:   return "Ring";
        case EmitterType::Line:   return "Line";
        case EmitterType::Burst:  return "Burst";
        case EmitterType::Vortex: return "Vortex";
        default: return "Unknown";
    }
}

// ─── Color Palette Enum ────────────────────────────────────────────────────────
enum class ColorPalette {
    NeonCyan,       // cyan-blue-white
    PlasmaFire,     // orange-magenta-yellow
    ElectricPurple, // purple-pink-blue
    MatrixGreen,    // green-lime-white
    Rainbow,        // full spectrum
    COUNT
};

inline const char* paletteName(ColorPalette p) {
    switch (p) {
        case ColorPalette::NeonCyan:       return "Neon Cyan";
        case ColorPalette::PlasmaFire:     return "Plasma Fire";
        case ColorPalette::ElectricPurple: return "Electric Purple";
        case ColorPalette::MatrixGreen:    return "Matrix Green";
        case ColorPalette::Rainbow:        return "Rainbow";
        default: return "Unknown";
    }
}

inline float paletteBaseHue(ColorPalette p) {
    switch (p) {
        case ColorPalette::NeonCyan:       return 180.f;
        case ColorPalette::PlasmaFire:     return 15.f;
        case ColorPalette::ElectricPurple: return 280.f;
        case ColorPalette::MatrixGreen:    return 120.f;
        case ColorPalette::Rainbow:        return randFloat(0.f, 360.f);
        default: return 0.f;
    }
}

inline float paletteHueRange(ColorPalette p) {
    switch (p) {
        case ColorPalette::NeonCyan:       return 40.f;
        case ColorPalette::PlasmaFire:     return 50.f;
        case ColorPalette::ElectricPurple: return 60.f;
        case ColorPalette::MatrixGreen:    return 30.f;
        case ColorPalette::Rainbow:        return 0.f; // already randomized
        default: return 30.f;
    }
}

// ─── Physics Mode ──────────────────────────────────────────────────────────────
enum class PhysicsMode {
    Normal,        // standard gravity
    ZeroG,         // no gravity, free float
    Repel,         // particles repel from center
    Swirl,         // circular motion
    COUNT
};

inline const char* physicsName(PhysicsMode m) {
    switch (m) {
        case PhysicsMode::Normal: return "Gravity";
        case PhysicsMode::ZeroG:  return "Zero-G";
        case PhysicsMode::Repel:  return "Repel";
        case PhysicsMode::Swirl:  return "Swirl";
        default: return "Unknown";
    }
}

// ─── Emitter class ─────────────────────────────────────────────────────────────
class Emitter {
public:
    sf::Vector2f   position;
    EmitterType    type          = EmitterType::Point;
    ColorPalette   palette       = ColorPalette::NeonCyan;
    PhysicsMode    physics       = PhysicsMode::Normal;
    float          emitRate      = 200.f;   // particles per second
    float          particleLife  = 2.5f;    // seconds
    float          speed         = 200.f;   // initial speed
    float          spread        = 360.f;   // emission cone angle (degrees)
    float          baseSize      = 3.5f;
    float          ringRadius    = 80.f;    // for Ring emitter
    float          lineLength    = 300.f;   // for Line emitter
    float          burstCooldown = 0.5f;    // for Burst emitter
    float          vortexStrength = 300.f;

    Emitter() = default;
    Emitter(sf::Vector2f pos, EmitterType t) : position(pos), type(t) {}

    // Spawn a single particle
    Particle spawn() const {
        Particle p;
        p.alive = true;
        p.age = 0.f;
        p.lifetime = particleLife * randFloat(0.7f, 1.3f);
        p.size = baseSize * randFloat(0.6f, 1.4f);
        p.drag = randFloat(0.96f, 0.995f);

        float baseHue = paletteBaseHue(palette);
        float range   = paletteHueRange(palette);
        p.hue = baseHue + randFloat(-range, range);

        // Position & velocity based on emitter type
        float angle;
        switch (type) {
        case EmitterType::Point:
            p.position = position;
            angle = randFloat(0.f, spread) - spread / 2.f + 270.f; // upward default
            angle = angle * 3.14159f / 180.f;
            p.velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed * randFloat(0.5f, 1.5f);
            break;

        case EmitterType::Ring: {
            float a = randFloat(0.f, 360.f) * 3.14159f / 180.f;
            float r = ringRadius * randFloat(0.9f, 1.1f);
            p.position = position + sf::Vector2f(std::cos(a), std::sin(a)) * r;
            // Velocity outward from ring center
            sf::Vector2f dir = normalize(p.position - position);
            p.velocity = dir * speed * randFloat(0.3f, 1.0f);
            break;
        }

        case EmitterType::Line: {
            float offset = randFloat(-lineLength / 2.f, lineLength / 2.f);
            p.position = position + sf::Vector2f(offset, 0.f);
            p.velocity = sf::Vector2f(randFloat(-30.f, 30.f), -speed * randFloat(0.5f, 1.5f));
            break;
        }

        case EmitterType::Burst:
            p.position = position + sf::Vector2f(randFloat(-5.f, 5.f), randFloat(-5.f, 5.f));
            angle = randFloat(0.f, 360.f) * 3.14159f / 180.f;
            p.velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed * randFloat(0.8f, 2.0f);
            p.lifetime *= 0.6f; // shorter-lived
            break;

        case EmitterType::Vortex: {
            float a = randFloat(0.f, 360.f) * 3.14159f / 180.f;
            float r = randFloat(10.f, 60.f);
            p.position = position + sf::Vector2f(std::cos(a), std::sin(a)) * r;
            // Tangential velocity (perpendicular to radial)
            sf::Vector2f radial = normalize(p.position - position);
            sf::Vector2f tangent(-radial.y, radial.x);
            p.velocity = tangent * speed * randFloat(0.5f, 1.2f) + radial * speed * 0.2f;
            break;
        }

        default:
            p.position = position;
            p.velocity = sf::Vector2f(randFloat(-speed, speed), randFloat(-speed, speed));
            break;
        }

        // Initial acceleration based on physics mode
        switch (physics) {
        case PhysicsMode::Normal:
            p.acceleration = sf::Vector2f(0.f, 120.f); // gravity down
            break;
        case PhysicsMode::ZeroG:
            p.acceleration = sf::Vector2f(0.f, 0.f);
            break;
        case PhysicsMode::Repel:
            p.acceleration = sf::Vector2f(0.f, 0.f); // handled in update
            break;
        case PhysicsMode::Swirl:
            p.acceleration = sf::Vector2f(0.f, 0.f); // handled in update
            break;
        default:
            break;
        }

        return p;
    }

    // Apply per-frame physics effects
    void applyPhysics(Particle& p, float dt) const {
        if (!p.alive) return;
        switch (physics) {
        case PhysicsMode::Repel: {
            sf::Vector2f dir = p.position - position;
            float dist = length(dir);
            if (dist > 1.f) {
                p.acceleration = normalize(dir) * (8000.f / (dist + 50.f));
            }
            break;
        }
        case PhysicsMode::Swirl: {
            sf::Vector2f toCenter = position - p.position;
            float dist = length(toCenter);
            if (dist > 1.f) {
                sf::Vector2f radial = normalize(toCenter);
                sf::Vector2f tangent(-radial.y, radial.x);
                // Pull toward center + tangential force
                p.acceleration = radial * 80.f + tangent * vortexStrength / (dist * 0.05f + 1.f);
            }
            break;
        }
        default:
            break;
        }
    }
};
