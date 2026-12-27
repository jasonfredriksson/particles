#pragma once

#include "SfmlCompat.h"

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>
#include <algorithm>
#include <cmath>

inline float lerp(float a, float b, float t) { return a + t * (b - a); }

inline float clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float length(const sf::Vector2f& v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

inline sf::Vector2f normalize(const sf::Vector2f& v) {
    const float len = length(v);
    return len > 0.0001f ? v / len : sf::Vector2f(0.f, 0.f);
}

inline sf::Color hsvToRgb(float h, float s, float v, float a = 1.f) {
    h = std::fmod(h, 360.f);
    if (h < 0.f) h += 360.f;
    s = clamp(s, 0.f, 1.f);
    v = clamp(v, 0.f, 1.f);
    a = clamp(a, 0.f, 1.f);

    const float c = v * s;
    const float x = c * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
    const float m = v - c;
    float r = 0.f, g = 0.f, b = 0.f;
    if (h < 60.f)       { r = c; g = x; }
    else if (h < 120.f) { r = x; g = c; }
    else if (h < 180.f) { g = c; b = x; }
    else if (h < 240.f) { g = x; b = c; }
    else if (h < 300.f) { r = x; b = c; }
    else                { r = c; b = x; }

    return sf::Color(
        static_cast<ColorChannel>(std::lround((r + m) * 255.f)),
        static_cast<ColorChannel>(std::lround((g + m) * 255.f)),
        static_cast<ColorChannel>(std::lround((b + m) * 255.f)),
        static_cast<ColorChannel>(std::lround(a * 255.f))
    );
}
