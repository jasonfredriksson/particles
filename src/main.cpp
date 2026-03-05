// ╔══════════════════════════════════════════════════════════════════════════════╗
// ║                     NEON PARTICLE ENGINE — C++ / SFML                       ║
// ║  A glowing plasma particle visualizer with multiple emitters, palettes,     ║
// ║  physics modes, mouse interaction and additive-blend glow rendering.        ║
// ╚══════════════════════════════════════════════════════════════════════════════╝

#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>

#include "ParticleSystem.h"
#include "HUD.h"

// ─── Config ────────────────────────────────────────────────────────────────────
static const unsigned int WINDOW_W = 1280;
static const unsigned int WINDOW_H = 720;
static const std::string  TITLE    = "Neon Particle Engine";

int main() {
    // ── Window setup ───────────────────────────────────────────────────────────
    sf::ContextSettings settings;
    settings.antialiasingLevel = 4;
    sf::RenderWindow window(sf::VideoMode(WINDOW_W, WINDOW_H), TITLE,
                            sf::Style::Close | sf::Style::Titlebar, settings);
    window.setFramerateLimit(120);

    // ── Post-processing: render to texture for bloom effect ────────────────────
    sf::RenderTexture sceneRT;
    sceneRT.create(WINDOW_W, WINDOW_H);

    sf::RenderTexture bloomRT;
    bloomRT.create(WINDOW_W / 4, WINDOW_H / 4); // downscaled for blur

    // ── Particle system ────────────────────────────────────────────────────────
    ParticleSystem particles(WINDOW_W, WINDOW_H);

    Emitter emitter;
    emitter.position = sf::Vector2f(WINDOW_W / 2.f, WINDOW_H / 2.f);
    emitter.type     = EmitterType::Vortex;
    emitter.palette  = ColorPalette::NeonCyan;
    emitter.physics  = PhysicsMode::Swirl;
    emitter.emitRate = 300.f;
    emitter.speed    = 180.f;
    particles.setEmitter(emitter);

    // ── HUD ────────────────────────────────────────────────────────────────────
    HUD hud;
    if (!hud.init("")) {
        std::cerr << "Warning: Could not load any font for HUD\n";
    }

    // ── Trail effect: semi-transparent clear ───────────────────────────────────
    sf::RectangleShape trailClear(sf::Vector2f(WINDOW_W, WINDOW_H));
    trailClear.setFillColor(sf::Color(0, 0, 0, 25)); // very faint clear = trails

    // ── Main loop ──────────────────────────────────────────────────────────────
    sf::Clock clock;
    float fps = 0.f;
    float fpsTimer = 0.f;
    int   frameCount = 0;
    bool  mouseAttract = false;
    bool  mouseRepel   = false;

    while (window.isOpen()) {
        // ── Events ─────────────────────────────────────────────────────────────
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed) {
                Emitter& em = particles.getEmitter();

                switch (event.key.code) {
                case sf::Keyboard::Escape:
                    window.close();
                    break;
                case sf::Keyboard::H:
                    hud.visible = !hud.visible;
                    break;

                // Emitter types: 1-5
                case sf::Keyboard::Num1: em.type = EmitterType::Point;  break;
                case sf::Keyboard::Num2: em.type = EmitterType::Ring;   break;
                case sf::Keyboard::Num3: em.type = EmitterType::Line;   break;
                case sf::Keyboard::Num4: em.type = EmitterType::Burst;  break;
                case sf::Keyboard::Num5: em.type = EmitterType::Vortex; break;

                // Palette cycling
                case sf::Keyboard::Q:
                    em.palette = static_cast<ColorPalette>(
                        ((int)em.palette + (int)ColorPalette::COUNT - 1) % (int)ColorPalette::COUNT);
                    break;
                case sf::Keyboard::W:
                    em.palette = static_cast<ColorPalette>(
                        ((int)em.palette + 1) % (int)ColorPalette::COUNT);
                    break;

                // Physics mode cycling
                case sf::Keyboard::A:
                    em.physics = static_cast<PhysicsMode>(
                        ((int)em.physics + (int)PhysicsMode::COUNT - 1) % (int)PhysicsMode::COUNT);
                    break;
                case sf::Keyboard::S:
                    em.physics = static_cast<PhysicsMode>(
                        ((int)em.physics + 1) % (int)PhysicsMode::COUNT);
                    break;

                // Emit rate
                case sf::Keyboard::Up:
                    em.emitRate = std::min(5000.f, em.emitRate + 50.f);
                    break;
                case sf::Keyboard::Down:
                    em.emitRate = std::max(10.f, em.emitRate - 50.f);
                    break;

                // Speed
                case sf::Keyboard::Right:
                    em.speed = std::min(800.f, em.speed + 20.f);
                    break;
                case sf::Keyboard::Left:
                    em.speed = std::max(20.f, em.speed - 20.f);
                    break;

                // Teleport emitter to mouse
                case sf::Keyboard::Space: {
                    sf::Vector2i mpos = sf::Mouse::getPosition(window);
                    em.position = sf::Vector2f(static_cast<float>(mpos.x),
                                               static_cast<float>(mpos.y));
                    break;
                }

                default:
                    break;
                }
            }

            // Mouse buttons
            if (event.type == sf::Event::MouseButtonPressed) {
                if (event.mouseButton.button == sf::Mouse::Left)
                    mouseAttract = true;
                if (event.mouseButton.button == sf::Mouse::Right)
                    mouseRepel = true;
            }
            if (event.type == sf::Event::MouseButtonReleased) {
                if (event.mouseButton.button == sf::Mouse::Left)
                    mouseAttract = false;
                if (event.mouseButton.button == sf::Mouse::Right)
                    mouseRepel = false;
            }
        }

        // ── Update ─────────────────────────────────────────────────────────────
        float dt = clock.restart().asSeconds();
        dt = std::min(dt, 1.f / 30.f); // cap delta to avoid explosion

        // FPS counter
        fpsTimer += dt;
        ++frameCount;
        if (fpsTimer >= 0.5f) {
            fps = frameCount / fpsTimer;
            fpsTimer = 0.f;
            frameCount = 0;
        }

        // Mouse position
        sf::Vector2i mpos = sf::Mouse::getPosition(window);
        particles.setMousePos(sf::Vector2f(static_cast<float>(mpos.x),
                                           static_cast<float>(mpos.y)));
        particles.setMouseAttract(mouseAttract);
        particles.setMouseRepel(mouseRepel);

        particles.update(dt);

        // ── Render to scene texture ────────────────────────────────────────────
        // Draw trail overlay (darkens previous frame slightly → motion trails)
        sceneRT.draw(trailClear, sf::BlendAlpha);

        // Draw particles with additive blending
        particles.draw(sceneRT);
        sceneRT.display();

        // ── Bloom pass: downscale scene, draw additively ───────────────────────
        bloomRT.clear(sf::Color::Black);
        sf::Sprite sceneSprite(sceneRT.getTexture());
        sceneSprite.setScale(
            static_cast<float>(bloomRT.getSize().x) / WINDOW_W,
            static_cast<float>(bloomRT.getSize().y) / WINDOW_H
        );
        bloomRT.draw(sceneSprite, sf::BlendAdd);
        bloomRT.display();

        // ── Composite to window ────────────────────────────────────────────────
        window.clear(sf::Color::Black);

        // Base scene
        sf::Sprite finalScene(sceneRT.getTexture());
        window.draw(finalScene);

        // Bloom overlay (upscaled, additive)
        sf::Sprite bloomSprite(bloomRT.getTexture());
        bloomSprite.setScale(
            static_cast<float>(WINDOW_W)  / bloomRT.getSize().x,
            static_cast<float>(WINDOW_H) / bloomRT.getSize().y
        );
        bloomSprite.setColor(sf::Color(255, 255, 255, 120)); // subtle bloom
        window.draw(bloomSprite, sf::BlendAdd);

        // HUD on top
        hud.draw(window, particles.getEmitter(), particles.getActiveCount(),
                 fps, mouseAttract, mouseRepel);

        window.display();
    }

    return 0;
}
