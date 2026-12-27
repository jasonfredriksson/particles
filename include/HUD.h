#pragma once

#include "Emitter.h"

#include <SFML/Graphics.hpp>
#include <string>

class HUD {
public:
    bool visible = true;

    bool init(const std::string& fontPath = "");
    bool hasFont() const { return m_fontLoaded; }

    void draw(sf::RenderTarget& target, const Emitter& emitter,
              std::size_t particleCount, std::size_t capacity, float fps,
              bool attracting, bool repelling, bool paused, bool bloom,
              bool trails) const;

private:
    sf::Font m_font;
    sf::Text m_text;
    bool m_fontLoaded = false;
};
