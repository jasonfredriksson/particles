#include "AppConfig.h"
#include "CliParse.h"
#include "HUD.h"
#include "MathUtils.h"
#include "ParticleSystem.h"
#include "Random.h"
#include "SfmlCompat.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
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
        << "  --screenshot PATH      Save a PNG of the last rendered frame on exit\n"
        << "  --no-hud               Start with the HUD hidden\n";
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
    if (!resizeRenderTexture(sceneRT, width, height)) return false;
    if (!resizeRenderTexture(bloomRT, std::max(1u, width / 4), std::max(1u, height / 4))) return false;
    sceneRT.clear(sf::Color::Black);
    sceneRT.display();
    bloomRT.clear(sf::Color::Black);
    bloomRT.display();
    return true;
}

bool saveScreenshot(const sf::RenderWindow& window, const std::string& path) {
    sf::Texture texture;
    if (!resizeTexture(texture, window.getSize().x, window.getSize().y)) return false;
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
    setAntiAliasing(settings, 4);

    const auto style = sf::Style::Close | sf::Style::Titlebar | sf::Style::Resize;
#if NEON_SFML3
    sf::RenderWindow window(makeVideoMode(opt.width, opt.height), "Neon Particle Engine",
                            style, sf::State::Windowed, settings);
#else
    sf::RenderWindow window(makeVideoMode(opt.width, opt.height), "Neon Particle Engine",
                            style, settings);
#endif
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
    bool screenshotFailed = false;
    bool closeRequested = false;

    auto applyResize = [&](unsigned int newW, unsigned int newH) {
        width = std::max(Config::MinWindowWidth, newW);
        height = std::max(Config::MinWindowHeight, newH);
        if (width != newW || height != newH) {
            window.setSize(sf::Vector2u(width, height));
        }
        window.setView(sf::View(makeFloatRect(0.f, 0.f, static_cast<float>(width), static_cast<float>(height))));
        particles.setBounds(width, height);
        trailClear.setSize(sf::Vector2f(static_cast<float>(width), static_cast<float>(height)));
        offscreenOk = recreateTargets(sceneRT, bloomRT, width, height);
        particles.getEmitter().position.x = clamp(particles.getEmitter().position.x, 0.f, static_cast<float>(width));
        particles.getEmitter().position.y = clamp(particles.getEmitter().position.y, 0.f, static_cast<float>(height));
    };

    auto handleKey = [&](KeyCode code) {
        Emitter& em = particles.getEmitter();
        if (code == KeyEscape) {
            closeRequested = true;
        } else if (code == KeyH) {
            hud.visible = !hud.visible;
        } else if (code == KeyP) {
            paused = !paused;
        } else if (code == KeyR) {
            particles.clear();
            if (offscreenOk) {
                sceneRT.clear(sf::Color::Black);
                sceneRT.display();
            }
        } else if (code == KeyB) {
            bloomEnabled = !bloomEnabled;
        } else if (code == KeyT) {
            trailsEnabled = !trailsEnabled;
            if (!trailsEnabled && offscreenOk) {
                sceneRT.clear(sf::Color::Black);
                sceneRT.display();
            }
        } else if (code == KeyF12) {
            const std::string path = "neon-screenshot-" + std::to_string(screenshotIndex++) + ".png";
            if (saveScreenshot(window, path)) {
                std::cout << "Saved " << path << "\n";
            } else {
                std::cerr << "Failed to save " << path << "\n";
            }
        } else if (code == KeyNum1) {
            em.type = EmitterType::Point;
        } else if (code == KeyNum2) {
            em.type = EmitterType::Ring;
        } else if (code == KeyNum3) {
            em.type = EmitterType::Line;
        } else if (code == KeyNum4) {
            em.type = EmitterType::Burst;
        } else if (code == KeyNum5) {
            em.type = EmitterType::Vortex;
        } else if (code == KeyQ) {
            em.palette = static_cast<ColorPalette>(
                (static_cast<int>(em.palette) + static_cast<int>(ColorPalette::COUNT) - 1)
                % static_cast<int>(ColorPalette::COUNT));
        } else if (code == KeyW) {
            em.palette = static_cast<ColorPalette>(
                (static_cast<int>(em.palette) + 1) % static_cast<int>(ColorPalette::COUNT));
        } else if (code == KeyA) {
            em.physics = static_cast<PhysicsMode>(
                (static_cast<int>(em.physics) + static_cast<int>(PhysicsMode::COUNT) - 1)
                % static_cast<int>(PhysicsMode::COUNT));
        } else if (code == KeyS) {
            em.physics = static_cast<PhysicsMode>(
                (static_cast<int>(em.physics) + 1) % static_cast<int>(PhysicsMode::COUNT));
        } else if (code == KeyUp) {
            em.emitRate = std::min(Config::MaxEmitRate, em.emitRate + 50.f);
        } else if (code == KeyDown) {
            em.emitRate = std::max(Config::MinEmitRate, em.emitRate - 50.f);
        } else if (code == KeyRight) {
            em.speed = std::min(Config::MaxSpeed, em.speed + 20.f);
        } else if (code == KeyLeft) {
            em.speed = std::max(Config::MinSpeed, em.speed - 20.f);
        } else if (code == KeySpace) {
            em.position = mouseWorld(window);
        }
    };

    while (window.isOpen()) {
#if NEON_SFML3
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                closeRequested = true;
            }
            if (event->is<sf::Event::FocusLost>()) {
                mouseAttract = false;
                mouseRepel = false;
            }
            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                applyResize(resized->size.x, resized->size.y);
            }
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                handleKey(keyPressed->code);
            }
            if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (pressed->button == MouseLeft)  mouseAttract = true;
                if (pressed->button == MouseRight) mouseRepel = true;
            }
            if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (released->button == MouseLeft)  mouseAttract = false;
                if (released->button == MouseRight) mouseRepel = false;
            }
        }
#else
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                closeRequested = true;
            }
            if (event.type == sf::Event::LostFocus) {
                mouseAttract = false;
                mouseRepel = false;
            }
            if (event.type == sf::Event::Resized) {
                applyResize(event.size.width, event.size.height);
            }
            if (event.type == sf::Event::KeyPressed) {
                handleKey(event.key.code);
            }
            if (event.type == sf::Event::MouseButtonPressed) {
                if (event.mouseButton.button == MouseLeft)  mouseAttract = true;
                if (event.mouseButton.button == MouseRight) mouseRepel = true;
            }
            if (event.type == sf::Event::MouseButtonReleased) {
                if (event.mouseButton.button == MouseLeft)  mouseAttract = false;
                if (event.mouseButton.button == MouseRight) mouseRepel = false;
            }
        }
#endif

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
                sceneRT.draw(trailClear, BlendAlpha);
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
                setSpriteScale(sceneSprite,
                    static_cast<float>(bloomRT.getSize().x) / static_cast<float>(width),
                    static_cast<float>(bloomRT.getSize().y) / static_cast<float>(height));
                bloomRT.draw(sceneSprite, BlendAdd);
                bloomRT.display();

                sf::Sprite bloomSprite(bloomRT.getTexture());
                setSpriteScale(bloomSprite,
                    static_cast<float>(width) / static_cast<float>(bloomRT.getSize().x),
                    static_cast<float>(height) / static_cast<float>(bloomRT.getSize().y));
                bloomSprite.setColor(sf::Color(255, 255, 255, 120));
                window.draw(bloomSprite, BlendAdd);
            }
        } else {
            window.clear(sf::Color::Black);
            particles.draw(window);
        }

        hud.draw(window, particles.getEmitter(), particles.getActiveCount(),
                 particles.getCapacity(), fps, mouseAttract, mouseRepel,
                 paused, bloomEnabled, trailsEnabled, width, height);

        window.display();
        ++renderedFrames;

        const bool finishedFrames = opt.frames > 0 && renderedFrames >= opt.frames;
        if (closeRequested || finishedFrames) {
            if (!opt.screenshotPath.empty() && !screenshotSaved) {
                if (!saveScreenshot(window, opt.screenshotPath)) {
                    std::cerr << "Failed to save screenshot to " << opt.screenshotPath << "\n";
                    screenshotFailed = true;
                } else {
                    screenshotSaved = true;
                }
            }
            window.close();
        }
    }

    if (!opt.screenshotPath.empty() && !screenshotSaved) {
        std::cerr << "Screenshot was not saved\n";
        return 1;
    }
    if (screenshotFailed) return 1;

    return 0;
}
