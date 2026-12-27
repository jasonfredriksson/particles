#pragma once

#include "AppConfig.h"
#include "Emitter.h"

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <memory>
#include <vector>

class ParticleSystem {
public:
    static constexpr std::size_t MAX_PARTICLES = Config::MaxParticles;

    ParticleSystem(unsigned int windowW, unsigned int windowH);

    void setEmitter(const Emitter& e) { m_emitter = e; }
    Emitter& getEmitter() { return m_emitter; }
    const Emitter& getEmitter() const { return m_emitter; }

    void setBounds(unsigned int windowW, unsigned int windowH);
    void setMousePos(sf::Vector2f pos) { m_mousePos = pos; }
    void setMouseAttract(bool on) { m_mouseAttract = on; }
    void setMouseRepel(bool on) { m_mouseRepel = on; }

    std::size_t getActiveCount() const { return m_live.size(); }
    std::size_t getCapacity() const { return MAX_PARTICLES; }

    void clear();
    void update(float dt);
    void draw(sf::RenderTarget& target);

    const Particle& particle(std::size_t index) const { return m_particles[index]; }

private:
    std::vector<Particle>     m_particles;
    std::vector<std::size_t>  m_live;
    std::vector<std::size_t>  m_free;
    sf::VertexArray           m_vertices;
    // Created on first draw. sf::Texture needs an OpenGL context / display.
    std::unique_ptr<sf::Texture> m_glowTexture;
    bool                      m_glowReady = false;
    Emitter                   m_emitter;

    unsigned int m_windowW = 0;
    unsigned int m_windowH = 0;
    float  m_emitAccum  = 0.f;
    float  m_burstTimer = 0.f;

    sf::Vector2f m_mousePos;
    bool m_mouseAttract = false;
    bool m_mouseRepel   = false;

    bool spawnOne();
    void updateVertices();
    void ensureGlowTexture();
    void createGlowTexture(unsigned int size);
};
