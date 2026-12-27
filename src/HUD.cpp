#include "HUD.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

bool HUD::init(const std::string& fontPath) {
    m_fontLoaded = false;
    if (!fontPath.empty() && openFont(m_font, fontPath)) {
        m_fontLoaded = true;
    } else {
        const char* fallbacks[] = {
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
            "/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf",
            "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
            "C:\\Windows\\Fonts\\consola.ttf",
            "C:\\Windows\\Fonts\\segoeui.ttf",
            "C:\\Windows\\Fonts\\arial.ttf",
            "/System/Library/Fonts/Menlo.ttc",
            "/Library/Fonts/Arial.ttf"
        };
        for (const char* fb : fallbacks) {
            if (openFont(m_font, fb)) {
                m_fontLoaded = true;
                break;
            }
        }
    }

    if (!m_fontLoaded) return false;

#if NEON_SFML3
    m_text.emplace(m_font);
#else
    m_text.emplace();
    m_text->setFont(m_font);
#endif
    m_text->setCharacterSize(14);
    m_text->setFillColor(sf::Color(200, 220, 255, 220));
    return true;
}

void HUD::draw(sf::RenderTarget& target, const Emitter& emitter,
               std::size_t particleCount, std::size_t capacity, float fps,
               bool attracting, bool repelling, bool paused, bool bloom,
               bool trails, unsigned int windowW, unsigned int windowH) const
{
    if (!visible || !m_fontLoaded || !m_text) return;

    constexpr float panelW = 328.f;
    constexpr float panelH = 438.f;
    constexpr float margin = 10.f;
    float scale = 1.f;
    if (windowW > 0 && panelW + margin * 2.f > static_cast<float>(windowW)) {
        scale = std::min(scale, (static_cast<float>(windowW) - margin * 2.f) / panelW);
    }
    if (windowH > 0 && panelH + margin * 2.f > static_cast<float>(windowH)) {
        scale = std::min(scale, (static_cast<float>(windowH) - margin * 2.f) / panelH);
    }
    scale = std::max(0.4f, scale);

    sf::RectangleShape panel(sf::Vector2f(panelW, panelH));
    setDrawablePosition(panel, margin, margin);
    setDrawableScale(panel, scale, scale);
    panel.setFillColor(sf::Color(0, 0, 0, 150));
    panel.setOutlineColor(sf::Color(80, 120, 200, 120));
    panel.setOutlineThickness(1.f);
    target.draw(panel);

    std::ostringstream ss;
    ss << std::fixed << std::setprecision(0);
    ss << "  NEON PARTICLE ENGINE\n";
    ss << "  ===============================\n";
    ss << "  Particles: " << particleCount << " / " << capacity << "\n";
    ss << "  FPS:       ";
    if (fps > 0.f) ss << fps;
    else ss << "--";
    ss << (paused ? "   [PAUSED]" : "") << "\n";
    ss << "\n";
    ss << "  Emitter:   " << emitterName(emitter.type) << "\n";
    ss << "  Palette:   " << paletteName(emitter.palette) << "\n";
    ss << "  Physics:   " << physicsName(emitter.physics) << "\n";
    ss << "  Rate:      " << emitter.emitRate << " /s\n";
    ss << "  Speed:     " << emitter.speed << "\n";
    ss << "  Bloom:     " << (bloom ? "On" : "Off")
       << "    Trails: " << (trails ? "On" : "Off") << "\n";
    ss << "\n";
    ss << "  --- CONTROLS -----------------\n";
    ss << "  [1-5]    Emitter type\n";
    ss << "  [Q/W]    Cycle palette\n";
    ss << "  [A/S]    Cycle physics\n";
    ss << "  [Up/Dn]  Emit rate\n";
    ss << "  [Lt/Rt]  Particle speed\n";
    ss << "  [LMB]    Attract" << (attracting ? "  *" : "") << "\n";
    ss << "  [RMB]    Repel"   << (repelling ? "  *" : "") << "\n";
    ss << "  [Space]  Move emitter to mouse\n";
    ss << "  [P]      Pause\n";
    ss << "  [R]      Reset particles\n";
    ss << "  [B]/[T]  Bloom / trails\n";
    ss << "  [F12]    Save screenshot\n";
    ss << "  [H]      Toggle HUD\n";
    ss << "  [Esc]    Quit";

    sf::Text txt = *m_text;
    txt.setString(ss.str());
    setDrawablePosition(txt, margin, margin + 2.f);
    setDrawableScale(txt, scale, scale);
    target.draw(txt);
}
