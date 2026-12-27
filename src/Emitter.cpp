#include "Emitter.h"

#include "MathUtils.h"
#include "Random.h"

#include <cmath>

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kDegToRad = kPi / 180.f;
}

const char* emitterName(EmitterType t) {
    switch (t) {
        case EmitterType::Point:  return "Point";
        case EmitterType::Ring:   return "Ring";
        case EmitterType::Line:   return "Line";
        case EmitterType::Burst:  return "Burst";
        case EmitterType::Vortex: return "Vortex";
        default: return "Unknown";
    }
}

const char* paletteName(ColorPalette p) {
    switch (p) {
        case ColorPalette::NeonCyan:       return "Neon Cyan";
        case ColorPalette::PlasmaFire:     return "Plasma Fire";
        case ColorPalette::ElectricPurple: return "Electric Purple";
        case ColorPalette::MatrixGreen:    return "Matrix Green";
        case ColorPalette::Rainbow:        return "Rainbow";
        default: return "Unknown";
    }
}

float paletteBaseHue(ColorPalette p) {
    switch (p) {
        case ColorPalette::NeonCyan:       return 180.f;
        case ColorPalette::PlasmaFire:     return 15.f;
        case ColorPalette::ElectricPurple: return 280.f;
        case ColorPalette::MatrixGreen:    return 120.f;
        case ColorPalette::Rainbow:        return randFloat(0.f, 360.f);
        default: return 0.f;
    }
}

float paletteHueRange(ColorPalette p) {
    switch (p) {
        case ColorPalette::NeonCyan:       return 40.f;
        case ColorPalette::PlasmaFire:     return 50.f;
        case ColorPalette::ElectricPurple: return 60.f;
        case ColorPalette::MatrixGreen:    return 30.f;
        case ColorPalette::Rainbow:        return 0.f;
        default: return 30.f;
    }
}

const char* physicsName(PhysicsMode m) {
    switch (m) {
        case PhysicsMode::Normal: return "Gravity";
        case PhysicsMode::ZeroG:  return "Zero-G";
        case PhysicsMode::Repel:  return "Repel";
        case PhysicsMode::Swirl:  return "Swirl";
        default: return "Unknown";
    }
}

Particle Emitter::spawn() const {
    Particle p;
    p.alive = true;
    p.age = 0.f;
    p.lifetime = particleLife * randFloat(0.7f, 1.3f);
    p.size = baseSize * randFloat(0.6f, 1.4f);
    p.drag = randFloat(0.96f, 0.995f);

    const float baseHue = paletteBaseHue(palette);
    const float range   = paletteHueRange(palette);
    p.hue = baseHue + randFloat(-range, range);

    float angle = 0.f;
    switch (type) {
    case EmitterType::Point:
        p.position = position;
        angle = randFloat(0.f, spread) - spread / 2.f + 270.f; // 360 = full spray
        angle *= kDegToRad;
        p.velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed * randFloat(0.5f, 1.5f);
        break;

    case EmitterType::Ring: {
        const float a = randFloat(0.f, 360.f) * kDegToRad;
        const float r = ringRadius * randFloat(0.9f, 1.1f);
        p.position = position + sf::Vector2f(std::cos(a), std::sin(a)) * r;
        const sf::Vector2f dir = normalize(p.position - position);
        p.velocity = dir * speed * randFloat(0.3f, 1.0f);
        break;
    }

    case EmitterType::Line: {
        const float offset = randFloat(-lineLength / 2.f, lineLength / 2.f);
        p.position = position + sf::Vector2f(offset, 0.f);
        p.velocity = sf::Vector2f(randFloat(-30.f, 30.f), -speed * randFloat(0.5f, 1.5f));
        break;
    }

    case EmitterType::Burst:
        p.position = position + sf::Vector2f(randFloat(-5.f, 5.f), randFloat(-5.f, 5.f));
        angle = randFloat(0.f, 360.f) * kDegToRad;
        p.velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed * randFloat(0.8f, 2.0f);
        p.lifetime *= 0.6f;
        break;

    case EmitterType::Vortex: {
        const float a = randFloat(0.f, 360.f) * kDegToRad;
        const float r = randFloat(10.f, 60.f);
        p.position = position + sf::Vector2f(std::cos(a), std::sin(a)) * r;
        const sf::Vector2f radial = normalize(p.position - position);
        const sf::Vector2f tangent(-radial.y, radial.x);
        p.velocity = tangent * speed * randFloat(0.5f, 1.2f) + radial * speed * 0.2f;
        break;
    }

    default:
        p.position = position;
        p.velocity = sf::Vector2f(randFloat(-speed, speed), randFloat(-speed, speed));
        break;
    }

    switch (physics) {
    case PhysicsMode::Normal:
        p.acceleration = sf::Vector2f(0.f, 120.f);
        break;
    case PhysicsMode::ZeroG:
    case PhysicsMode::Repel:
    case PhysicsMode::Swirl:
        p.acceleration = sf::Vector2f(0.f, 0.f);
        break;
    default:
        break;
    }

    return p;
}

void Emitter::applyPhysics(Particle& p) const {
    if (!p.alive) return;
    switch (physics) {
    case PhysicsMode::Repel: {
        const sf::Vector2f dir = p.position - position;
        const float dist = length(dir);
        if (dist > 1.f) {
            p.acceleration = normalize(dir) * (8000.f / (dist + 50.f));
        }
        break;
    }
    case PhysicsMode::Swirl: {
        const sf::Vector2f toCenter = position - p.position;
        const float dist = length(toCenter);
        if (dist > 1.f) {
            const sf::Vector2f radial = normalize(toCenter);
            const sf::Vector2f tangent(-radial.y, radial.x);
            p.acceleration = radial * 80.f + tangent * vortexStrength / (dist * 0.05f + 1.f);
        }
        break;
    }
    default:
        break;
    }
}
