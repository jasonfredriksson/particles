#include "AppConfig.h"
#include "HUD.h"
#include "MathUtils.h"
#include "ParticleSystem.h"
#include "Random.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>

namespace {

struct Options {
    unsigned int width  = Config::DefaultWindowWidth;
    unsigned int height = Config::DefaultWindowHeight;
    int frames = -1;                 // <0 means run until the user quits
    std::optional<unsigned int> seed;
    std::string screenshotPath;
    bool showHelp = false;
    bool hideHud = false;
};

void printHelp(const char* argv0) {
    std::cout
        << "Neon Particle Engine\n\n"
        << "Usage: " << argv0 << " [options]\n\n"
        << "  --help                 Show this help text\n"
        << "  --width N              Window width (default 1280)\n"
        << "  --height N             Window height (default 720)\n"
        << "  --seed N               Seed the particle RNG\n"
        << "  --frames N             Render N frames, then exit\n"
        << "  --screenshot PATH      Save a PNG of the last rendered frame\n"
        << "  --no-hud               Start with the HUD hidden\n";
}

bool parseUnsigned(const char* text, unsigned int& out) {
    if (!text || !*text) return false;
    char* end = nullptr;
    const unsigned long value = std::strtoul(text, &end, 10);
    if (end == text || *end != '\0') return false;
    out = static_cast<unsigned int>(value);
    return true;
}

bool parseArgs(int argc, char** argv, Options& opt) {
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        auto needValue = [&](const char* name) -> const char* {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << name << "\n";
                return nullptr;
            }
            return argv[++i];
        };

        if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            opt.showHelp = true;
        } else if (std::strcmp(arg, "--no-hud") == 0) {
            opt.hideHud = true;
        } else if (std::strcmp(arg, "--width") == 0) {
            const char* v = needValue("--width");
            if (!v || !parseUnsigned(v, opt.width) || opt.width < Config::MinWindowWidth) {
                std::cerr << "Invalid --width\n";
                return false;
            }
        } else if (std::strcmp(arg, "--height") == 0) {
            const char* v = needValue("--height");
            if (!v || !parseUnsigned(v, opt.height) || opt.height < Config::MinWindowHeight) {
                std::cerr << "Invalid --height\n";
                return false;
            }
        } else if (std::strcmp(arg, "--seed") == 0) {
            const char* v = needValue("--seed");
            unsigned int seed = 0;
            if (!v || !parseUnsigned(v, seed)) {
                std::cerr << "Invalid --seed\n";
                return false;
            }
            opt.seed = seed;
        } else if (std::strcmp(arg, "--frames") == 0) {
            const char* v = needValue("--frames");
            unsigned int frames = 0;
            if (!v || !parseUnsigned(v, frames) || frames == 0) {
                std::cerr << "Invalid --frames\n";
                return false;
            }
            opt.frames = static_cast<int>(frames);
        } else if (std::strcmp(arg, "--screenshot") == 0) {
            const char* v = needValue("--screenshot");
            if (!v) return false;
            opt.screenshotPath = v;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            printHelp(argv[0]);
            return false;
        }
    }
    return true;
}

sf::Vector2f mouseWorld(const sf::RenderWindow& window) {
    const sf::Vector2i pixel = sf::Mouse::getPosition(window);
    return window.mapPixelToCoords(pixel);
}

bool recreateTargets(sf::RenderTexture& sceneRT, sf::RenderTexture& bloomRT,
                     unsigned int width, unsigned int height) {
    if (!sceneRT.create(width, height)) return false;
    if (!bloomRT.create(std::max(1u, width / 4), std::max(1u, height / 4))) return false;
    sceneRT.clear(sf::Color::Black);
    sceneRT.display();
    bloomRT.clear(sf::Color::Black);
    bloomRT.display();
    return true;
}

bool saveScreenshot(const sf::RenderWindow& window, const std::string& path) {
    sf::Texture texture;
    if (!texture.create(window.getSize().x, window.getSize().y)) return false;
    texture.update(window);
    return texture.copyToImage().saveToFile(path);
}

} // namespace

int main(int argc, char** argv) {
    Options opt;
    if (!parseArgs(argc, argv, opt)) return 1;
    if (opt.showHelp) {
        printHelp(argv[0]);
        return 0;
    }

    if (opt.seed) seedRng(*opt.seed);
    else seedRngFromDevice();

    sf::ContextSettings settings;
    settings.antialiasingLevel = 4;

    sf::RenderWindow window(
        sf::VideoMode(opt.width, opt.height),
        "Neon Particle Engine",
        sf::Style::Close | sf::Style::Titlebar | sf::Style::Resize,
        settings);
    if (!window.isOpen()) {
        std::cerr << "Failed to create the application window\n";
        return 1;
    }
    window.setFramerateLimit(opt.frames > 0 ? 0 : 120);
    window.setKeyRepeatEnabled(false);

    unsigned int width = window.getSize().x;
    unsigned int height = window.getSize().y;

    sf::RenderTexture sceneRT;
    sf::RenderTexture bloomRT;
    bool offscreenOk = recreateTargets(sceneRT, bloomRT, width, height);
    if (!offscreenOk) {
        std::cerr << "Warning: off-screen buffers unavailable; drawing directly to the window\n";
    }

    ParticleSystem particles(width, height);

    Emitter emitter;
    emitter.position = sf::Vector2f(width / 2.f, height / 2.f);
    emitter.type     = EmitterType::Vortex;
    emitter.palette  = ColorPalette::NeonCyan;
    emitter.physics  = PhysicsMode::Swirl;
    emitter.emitRate = Config::DefaultEmitRate;
    emitter.speed    = Config::DefaultSpeed;
    particles.setEmitter(emitter);

    HUD hud;
    hud.visible = !opt.hideHud;
    if (!hud.init()) {
        std::cerr << "Warning: Could not load any font for HUD\n";
    }

    sf::RectangleShape trailClear(sf::Vector2f(static_cast<float>(width), static_cast<float>(height)));
    trailClear.setFillColor(sf::Color(0, 0, 0, 25));

    sf::Clock clock;
    float fps = 0.f;
    float fpsTimer = 0.f;
    int frameCount = 0;
    int renderedFrames = 0;
    bool mouseAttract = false;
    bool mouseRepel = false;
    bool paused = false;
    bool bloomEnabled = true;
    bool trailsEnabled = true;
    int screenshotIndex = 1;
    bool screenshotSaved = false;

    auto applyResize = [&](unsigned int newW, unsigned int newH) {
        width = std::max(1u, newW);
        height = std::max(1u, newH);
        window.setView(sf::View(sf::FloatRect(0.f, 0.f, static_cast<float>(width), static_cast<float>(height))));
        particles.setBounds(width, height);
        trailClear.setSize(sf::Vector2f(static_cast<float>(width), static_cast<float>(height)));
        offscreenOk = recreateTargets(sceneRT, bloomRT, width, height);
        particles.getEmitter().position.x = clamp(particles.getEmitter().position.x, 0.f, static_cast<float>(width));
        particles.getEmitter().position.y = clamp(particles.getEmitter().position.y, 0.f, static_cast<float>(height));
    };

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::LostFocus) {
                mouseAttract = false;
                mouseRepel = false;
            }

            if (event.type == sf::Event::Resized) {
                applyResize(event.size.width, event.size.height);
            }

            if (event.type == sf::Event::KeyPressed) {
                Emitter& em = particles.getEmitter();

                switch (event.key.code) {
                case sf::Keyboard::Escape:
                    window.close();
                    break;
                case sf::Keyboard::H:
                    hud.visible = !hud.visible;
                    break;
                case sf::Keyboard::P:
                    paused = !paused;
                    break;
                case sf::Keyboard::R:
                    particles.clear();
                    if (offscreenOk) {
                        sceneRT.clear(sf::Color::Black);
                        sceneRT.display();
                    }
                    break;
                case sf::Keyboard::B:
                    bloomEnabled = !bloomEnabled;
                    break;
                case sf::Keyboard::T:
                    trailsEnabled = !trailsEnabled;
                    if (!trailsEnabled && offscreenOk) {
                        sceneRT.clear(sf::Color::Black);
                        sceneRT.display();
                    }
                    break;
                case sf::Keyboard::F12: {
                    const std::string path = "neon-screenshot-" + std::to_string(screenshotIndex++) + ".png";
                    if (saveScreenshot(window, path)) {
                        std::cout << "Saved " << path << "\n";
                    } else {
                        std::cerr << "Failed to save " << path << "\n";
                    }
                    break;
                }

                case sf::Keyboard::Num1: em.type = EmitterType::Point;  break;
                case sf::Keyboard::Num2: em.type = EmitterType::Ring;   break;
                case sf::Keyboard::Num3: em.type = EmitterType::Line;   break;
                case sf::Keyboard::Num4: em.type = EmitterType::Burst;  break;
                case sf::Keyboard::Num5: em.type = EmitterType::Vortex; break;

                case sf::Keyboard::Q:
                    em.palette = static_cast<ColorPalette>(
                        (static_cast<int>(em.palette) + static_cast<int>(ColorPalette::COUNT) - 1)
                        % static_cast<int>(ColorPalette::COUNT));
                    break;
                case sf::Keyboard::W:
                    em.palette = static_cast<ColorPalette>(
                        (static_cast<int>(em.palette) + 1) % static_cast<int>(ColorPalette::COUNT));
                    break;

                case sf::Keyboard::A:
                    em.physics = static_cast<PhysicsMode>(
                        (static_cast<int>(em.physics) + static_cast<int>(PhysicsMode::COUNT) - 1)
                        % static_cast<int>(PhysicsMode::COUNT));
                    break;
                case sf::Keyboard::S:
                    em.physics = static_cast<PhysicsMode>(
                        (static_cast<int>(em.physics) + 1) % static_cast<int>(PhysicsMode::COUNT));
                    break;

                case sf::Keyboard::Up:
                    em.emitRate = std::min(Config::MaxEmitRate, em.emitRate + 50.f);
                    break;
                case sf::Keyboard::Down:
                    em.emitRate = std::max(Config::MinEmitRate, em.emitRate - 50.f);
                    break;
                case sf::Keyboard::Right:
                    em.speed = std::min(Config::MaxSpeed, em.speed + 20.f);
                    break;
                case sf::Keyboard::Left:
                    em.speed = std::max(Config::MinSpeed, em.speed - 20.f);
                    break;

                case sf::Keyboard::Space: {
                    em.position = mouseWorld(window);
                    break;
                }

                default:
                    break;
                }
            }

            if (event.type == sf::Event::MouseButtonPressed) {
                if (event.mouseButton.button == sf::Mouse::Left)  mouseAttract = true;
                if (event.mouseButton.button == sf::Mouse::Right) mouseRepel = true;
            }
            if (event.type == sf::Event::MouseButtonReleased) {
                if (event.mouseButton.button == sf::Mouse::Left)  mouseAttract = false;
                if (event.mouseButton.button == sf::Mouse::Right) mouseRepel = false;
            }
        }

        float dt = clock.restart().asSeconds();
        dt = std::min(dt, Config::MaxDeltaSeconds);

        fpsTimer += dt;
        ++frameCount;
        if (fpsTimer >= 0.5f) {
            fps = frameCount / fpsTimer;
            fpsTimer = 0.f;
            frameCount = 0;
        }

        particles.setMousePos(mouseWorld(window));
        particles.setMouseAttract(mouseAttract);
        particles.setMouseRepel(mouseRepel);

        if (!paused) {
            particles.update(dt);
        }

        if (offscreenOk) {
            if (trailsEnabled) {
                sceneRT.draw(trailClear, sf::BlendAlpha);
            } else {
                sceneRT.clear(sf::Color::Black);
            }

            particles.draw(sceneRT);
            sceneRT.display();

            window.clear(sf::Color::Black);
            sf::Sprite finalScene(sceneRT.getTexture());
            window.draw(finalScene);

            if (bloomEnabled) {
                bloomRT.clear(sf::Color::Black);
                sf::Sprite sceneSprite(sceneRT.getTexture());
                sceneSprite.setScale(
                    static_cast<float>(bloomRT.getSize().x) / static_cast<float>(width),
                    static_cast<float>(bloomRT.getSize().y) / static_cast<float>(height));
                bloomRT.draw(sceneSprite, sf::BlendAdd);
                bloomRT.display();

                sf::Sprite bloomSprite(bloomRT.getTexture());
                bloomSprite.setScale(
                    static_cast<float>(width) / static_cast<float>(bloomRT.getSize().x),
                    static_cast<float>(height) / static_cast<float>(bloomRT.getSize().y));
                bloomSprite.setColor(sf::Color(255, 255, 255, 120));
                window.draw(bloomSprite, sf::BlendAdd);
            }
        } else {
            window.clear(sf::Color::Black);
            particles.draw(window);
        }

        hud.draw(window, particles.getEmitter(), particles.getActiveCount(),
                 particles.getCapacity(), fps, mouseAttract, mouseRepel,
                 paused, bloomEnabled, trailsEnabled);

        window.display();
        ++renderedFrames;

        const bool finishedFrames = opt.frames > 0 && renderedFrames >= opt.frames;
        if (finishedFrames) {
            if (!opt.screenshotPath.empty()) {
                if (!saveScreenshot(window, opt.screenshotPath)) {
                    std::cerr << "Failed to save screenshot to " << opt.screenshotPath << "\n";
                    return 1;
                }
                screenshotSaved = true;
            }
            window.close();
        }
    }

    if (!opt.screenshotPath.empty() && !screenshotSaved) {
        std::cerr << "Screenshot was not saved because the window closed early\n";
        return 1;
    }

    return 0;
}
