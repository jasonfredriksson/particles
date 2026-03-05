#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <random>

// ─── Utility ───────────────────────────────────────────────────────────────────
inline float lerp(float a, float b, float t) { return a + t * (b - a); }
inline float clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline float length(const sf::Vector2f& v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline sf::Vector2f normalize(const sf::Vector2f& v) {
    float len = length(v);
    return len > 0.0001f ? v / len : sf::Vector2f(0.f, 0.f);
}

// ─── Random engine (thread-local for safety) ──────────────────────────────────
inline std::mt19937& rng() {
    static thread_local std::mt19937 gen(std::random_device{}());
    return gen;
}

inline float randFloat(float lo, float hi) {
    return std::uniform_real_distribution<float>(lo, hi)(rng());
}

inline int randInt(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng());
}

// ─── HSV → RGB helper ─────────────────────────────────────────────────────────
inline sf::Color hsvToRgb(float h, float s, float v, float a = 1.f) {
    h = std::fmod(h, 360.f);
    if (h < 0) h += 360.f;
    float c = v * s;
    float x = c * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
    float m = v - c;
    float r = 0, g = 0, b = 0;
    if      (h < 60)  { r = c; g = x; }
    else if (h < 120) { r = x; g = c; }
    else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; }
    else if (h < 300) { r = x; b = c; }
    else              { r = c; b = x; }
    return sf::Color(
        static_cast<sf::Uint8>((r + m) * 255),
        static_cast<sf::Uint8>((g + m) * 255),
        static_cast<sf::Uint8>((b + m) * 255),
        static_cast<sf::Uint8>(a * 255)
    );
}

// ─── Particle struct ───────────────────────────────────────────────────────────
struct Particle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    sf::Vector2f acceleration;
    float lifetime;      // total lifetime in seconds
    float age;           // current age in seconds
    float size;          // base radius
    float hue;           // base hue (0-360)
    float drag;          // velocity damping
    bool  alive;

    Particle()
        : lifetime(1.f), age(0.f), size(3.f), hue(0.f), drag(0.98f), alive(false) {}

    float normalizedAge() const { return clamp(age / lifetime, 0.f, 1.f); }

    void update(float dt) {
        if (!alive) return;
        velocity += acceleration * dt;
        velocity *= drag;
        position += velocity * dt;
        age += dt;
        if (age >= lifetime) alive = false;
    }

    // Color shifts with age: bright → saturated → fades
    sf::Color getColor() const {
        float t = normalizedAge();
        float alpha = 1.f;
        // Fade in first 5%, fade out last 30%
        if (t < 0.05f) alpha = t / 0.05f;
        else if (t > 0.7f) alpha = 1.f - (t - 0.7f) / 0.3f;
        // Hue shifts over lifetime
        float h = std::fmod(hue + t * 60.f, 360.f);
        float s = lerp(0.8f, 1.0f, t);
        float v = lerp(1.0f, 0.6f, t);
        return hsvToRgb(h, s, v, clamp(alpha, 0.f, 1.f));
    }

    // Size pulses slightly then shrinks at end
    float getRadius() const {
        float t = normalizedAge();
        float scale = 1.f;
        if (t < 0.1f) scale = lerp(0.3f, 1.2f, t / 0.1f);
        else if (t < 0.3f) scale = lerp(1.2f, 1.0f, (t - 0.1f) / 0.2f);
        else scale = lerp(1.0f, 0.0f, (t - 0.3f) / 0.7f);
        return size * clamp(scale, 0.f, 2.f);
    }
};
