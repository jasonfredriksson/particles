#pragma once

#include "AppConfig.h"
#include "MathUtils.h"

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>
#include <cmath>

struct Particle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    sf::Vector2f acceleration;
    float lifetime = 1.f;   // total lifetime in seconds
    float age      = 0.f;   // current age in seconds
    float size     = 3.f;   // base radius
    float hue      = 0.f;   // base hue (0-360)
    float drag     = 0.98f; // velocity retained per 1/60 s
    bool  alive    = false;

    float normalizedAge() const {
        if (lifetime <= 0.f) return 1.f;
        return clamp(age / lifetime, 0.f, 1.f);
    }

    void update(float dt) {
        if (!alive) return;
        velocity += acceleration * dt;
        // Author drag at 60 Hz so motion stays consistent across frame rates.
        velocity *= std::pow(drag, dt * Config::DragReferenceHz);
        position += velocity * dt;
        age += dt;
        if (age >= lifetime) alive = false;
    }

    // Color shifts with age: bright → saturated → fades
    sf::Color getColor() const {
        const float t = normalizedAge();
        float alpha = 1.f;
        if (t < 0.05f) alpha = t / 0.05f;
        else if (t > 0.7f) alpha = 1.f - (t - 0.7f) / 0.3f;

        const float h = std::fmod(hue + t * 60.f + 360.f, 360.f);
        const float s = lerp(0.8f, 1.0f, t);
        const float v = lerp(1.0f, 0.6f, t);
        return hsvToRgb(h, s, v, clamp(alpha, 0.f, 1.f));
    }

    // Size pulses slightly then shrinks at end
    float getRadius() const {
        const float t = normalizedAge();
        float scale = 1.f;
        if (t < 0.1f) scale = lerp(0.3f, 1.2f, t / 0.1f);
        else if (t < 0.3f) scale = lerp(1.2f, 1.0f, (t - 0.1f) / 0.2f);
        else scale = lerp(1.0f, 0.0f, (t - 0.3f) / 0.7f);
        return size * clamp(scale, 0.f, 2.f);
    }
};
