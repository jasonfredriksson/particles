#pragma once
#include <SFML/Graphics.hpp>
#include "Emitter.h"
#include <string>
#include <sstream>
#include <iomanip>

class HUD {
public:
    bool visible = true;

    bool init(const std::string& fontPath) {
        if (!m_font.loadFromFile(fontPath)) {
            // Try common system font paths
            const char* fallbacks[] = {
                "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
                "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
                "/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf",
                "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
                "C:\\Windows\\Fonts\\consola.ttf",
                "/System/Library/Fonts/Menlo.ttc"
            };
            bool found = false;
            for (auto& fb : fallbacks) {
                if (m_font.loadFromFile(fb)) { found = true; break; }
            }
            if (!found) return false;
        }
        m_text.setFont(m_font);
        m_text.setCharacterSize(14);
        m_text.setFillColor(sf::Color(200, 220, 255, 200));
        return true;
    }

    void draw(sf::RenderTarget& target, const Emitter& emitter,
              size_t particleCount, float fps, bool attracting, bool repelling) const
    {
        if (!visible) return;

        // Background panel
        sf::RectangleShape panel(sf::Vector2f(310.f, 320.f));
        panel.setPosition(10.f, 10.f);
        panel.setFillColor(sf::Color(0, 0, 0, 140));
        panel.setOutlineColor(sf::Color(80, 120, 200, 100));
        panel.setOutlineThickness(1.f);
        target.draw(panel);

        std::ostringstream ss;
        ss << std::fixed << std::setprecision(0);
        ss << "  NEON PARTICLE ENGINE\n";
        ss << "  ═══════════════════════════════\n";
        ss << "  Particles: " << particleCount << " / 50000\n";
        ss << "  FPS:       " << fps << "\n";
        ss << "\n";
        ss << "  Emitter:   " << emitterName(emitter.type) << "\n";
        ss << "  Palette:   " << paletteName(emitter.palette) << "\n";
        ss << "  Physics:   " << physicsName(emitter.physics) << "\n";
        ss << "  Rate:      " << emitter.emitRate << " /s\n";
        ss << "  Speed:     " << emitter.speed << "\n";
        ss << "\n";
        ss << "  ─── CONTROLS ───────────────\n";
        ss << "  [1-5]    Emitter type\n";
        ss << "  [Q/W]    Cycle palette\n";
        ss << "  [A/S]    Cycle physics\n";
        ss << "  [↑/↓]    Emit rate\n";
        ss << "  [←/→]    Particle speed\n";
        ss << "  [LMB]    Attract" << (attracting ? " ●" : "") << "\n";
        ss << "  [RMB]    Repel"   << (repelling ? " ●" : "") << "\n";
        ss << "  [Space]  Move emitter to mouse\n";
        ss << "  [H]      Toggle HUD\n";
        ss << "  [Esc]    Quit";

        sf::Text txt = m_text;
        txt.setString(ss.str());
        txt.setPosition(10.f, 12.f);
        target.draw(txt);
    }

private:
    sf::Font m_font;
    sf::Text m_text;
};
