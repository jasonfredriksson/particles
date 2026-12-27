#pragma once

#include <SFML/Config.hpp>
#include <SFML/Graphics.hpp>

#include <cstdint>
#include <optional>
#include <string>

#if SFML_VERSION_MAJOR >= 3
#define NEON_SFML3 1
#else
#define NEON_SFML3 0
#endif

#if NEON_SFML3
using ColorChannel = std::uint8_t;
#else
using ColorChannel = sf::Uint8;
#endif

inline sf::VideoMode makeVideoMode(unsigned int width, unsigned int height) {
#if NEON_SFML3
    return sf::VideoMode({width, height});
#else
    return sf::VideoMode(width, height);
#endif
}

inline sf::FloatRect makeFloatRect(float x, float y, float w, float h) {
#if NEON_SFML3
    return sf::FloatRect({x, y}, {w, h});
#else
    return sf::FloatRect(x, y, w, h);
#endif
}

inline bool resizeRenderTexture(sf::RenderTexture& target, unsigned int width, unsigned int height) {
#if NEON_SFML3
    return target.resize({width, height});
#else
    return target.create(width, height);
#endif
}

inline bool resizeTexture(sf::Texture& texture, unsigned int width, unsigned int height) {
#if NEON_SFML3
    return texture.resize({width, height});
#else
    return texture.create(width, height);
#endif
}

inline void resizeImage(sf::Image& image, unsigned int width, unsigned int height, sf::Color color) {
#if NEON_SFML3
    image.resize({width, height}, color);
#else
    image.create(width, height, color);
#endif
}

inline void setImagePixel(sf::Image& image, unsigned int x, unsigned int y, sf::Color color) {
#if NEON_SFML3
    image.setPixel({x, y}, color);
#else
    image.setPixel(x, y, color);
#endif
}

inline bool openFont(sf::Font& font, const std::string& path) {
#if NEON_SFML3
    return font.openFromFile(path);
#else
    return font.loadFromFile(path);
#endif
}

inline void setSpriteScale(sf::Sprite& sprite, float x, float y) {
#if NEON_SFML3
    sprite.setScale({x, y});
#else
    sprite.setScale(x, y);
#endif
}

inline void setAntiAliasing(sf::ContextSettings& settings, unsigned int level) {
#if NEON_SFML3
    settings.antiAliasingLevel = level;
#else
    settings.antialiasingLevel = level;
#endif
}

inline void setDrawablePosition(sf::Transformable& drawable, float x, float y) {
#if NEON_SFML3
    drawable.setPosition({x, y});
#else
    drawable.setPosition(x, y);
#endif
}

inline void setDrawableScale(sf::Transformable& drawable, float x, float y) {
#if NEON_SFML3
    drawable.setScale({x, y});
#else
    drawable.setScale(x, y);
#endif
}

#if NEON_SFML3
inline const auto BlendAlpha = sf::BlendAlpha;
inline const auto BlendAdd = sf::BlendAdd;
inline constexpr auto PrimitiveTriangles = sf::PrimitiveType::Triangles;
inline constexpr auto KeyEscape = sf::Keyboard::Key::Escape;
inline constexpr auto KeyH = sf::Keyboard::Key::H;
inline constexpr auto KeyP = sf::Keyboard::Key::P;
inline constexpr auto KeyR = sf::Keyboard::Key::R;
inline constexpr auto KeyB = sf::Keyboard::Key::B;
inline constexpr auto KeyT = sf::Keyboard::Key::T;
inline constexpr auto KeyF12 = sf::Keyboard::Key::F12;
inline constexpr auto KeyNum1 = sf::Keyboard::Key::Num1;
inline constexpr auto KeyNum2 = sf::Keyboard::Key::Num2;
inline constexpr auto KeyNum3 = sf::Keyboard::Key::Num3;
inline constexpr auto KeyNum4 = sf::Keyboard::Key::Num4;
inline constexpr auto KeyNum5 = sf::Keyboard::Key::Num5;
inline constexpr auto KeyQ = sf::Keyboard::Key::Q;
inline constexpr auto KeyW = sf::Keyboard::Key::W;
inline constexpr auto KeyA = sf::Keyboard::Key::A;
inline constexpr auto KeyS = sf::Keyboard::Key::S;
inline constexpr auto KeyUp = sf::Keyboard::Key::Up;
inline constexpr auto KeyDown = sf::Keyboard::Key::Down;
inline constexpr auto KeyLeft = sf::Keyboard::Key::Left;
inline constexpr auto KeyRight = sf::Keyboard::Key::Right;
inline constexpr auto KeySpace = sf::Keyboard::Key::Space;
inline constexpr auto MouseLeft = sf::Mouse::Button::Left;
inline constexpr auto MouseRight = sf::Mouse::Button::Right;
using KeyCode = sf::Keyboard::Key;
using MouseButton = sf::Mouse::Button;
#else
inline const auto BlendAlpha = sf::BlendAlpha;
inline const auto BlendAdd = sf::BlendAdd;
inline constexpr auto PrimitiveTriangles = sf::Triangles;
inline constexpr auto KeyEscape = sf::Keyboard::Escape;
inline constexpr auto KeyH = sf::Keyboard::H;
inline constexpr auto KeyP = sf::Keyboard::P;
inline constexpr auto KeyR = sf::Keyboard::R;
inline constexpr auto KeyB = sf::Keyboard::B;
inline constexpr auto KeyT = sf::Keyboard::T;
inline constexpr auto KeyF12 = sf::Keyboard::F12;
inline constexpr auto KeyNum1 = sf::Keyboard::Num1;
inline constexpr auto KeyNum2 = sf::Keyboard::Num2;
inline constexpr auto KeyNum3 = sf::Keyboard::Num3;
inline constexpr auto KeyNum4 = sf::Keyboard::Num4;
inline constexpr auto KeyNum5 = sf::Keyboard::Num5;
inline constexpr auto KeyQ = sf::Keyboard::Q;
inline constexpr auto KeyW = sf::Keyboard::W;
inline constexpr auto KeyA = sf::Keyboard::A;
inline constexpr auto KeyS = sf::Keyboard::S;
inline constexpr auto KeyUp = sf::Keyboard::Up;
inline constexpr auto KeyDown = sf::Keyboard::Down;
inline constexpr auto KeyLeft = sf::Keyboard::Left;
inline constexpr auto KeyRight = sf::Keyboard::Right;
inline constexpr auto KeySpace = sf::Keyboard::Space;
inline constexpr auto MouseLeft = sf::Mouse::Left;
inline constexpr auto MouseRight = sf::Mouse::Right;
using KeyCode = sf::Keyboard::Key;
using MouseButton = sf::Mouse::Button;
#endif
