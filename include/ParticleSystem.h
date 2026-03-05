#pragma once
#include "Emitter.h"
#include <vector>
#include <algorithm>

class ParticleSystem {
public:
    static constexpr size_t MAX_PARTICLES = 50000;

    ParticleSystem(unsigned int windowW, unsigned int windowH)
        : m_windowW(windowW), m_windowH(windowH)
    {
        m_particles.resize(MAX_PARTICLES);
        m_vertices.setPrimitiveType(sf::Quads);
        m_vertices.resize(MAX_PARTICLES * 4);

        // Create a soft circle texture for glow
        createGlowTexture(64);
    }

    void setEmitter(const Emitter& e) { m_emitter = e; }
    Emitter& getEmitter() { return m_emitter; }
    const Emitter& getEmitter() const { return m_emitter; }

    // Mouse interaction
    void setMousePos(sf::Vector2f pos) { m_mousePos = pos; }
    void setMouseAttract(bool on)  { m_mouseAttract = on; }
    void setMouseRepel(bool on)    { m_mouseRepel = on; }

    size_t getActiveCount() const { return m_activeCount; }

    void update(float dt) {
        // Emit new particles
        m_emitAccum += m_emitter.emitRate * dt;
        int toEmit = static_cast<int>(m_emitAccum);
        m_emitAccum -= toEmit;

        // For Burst mode: emit in bursts
        if (m_emitter.type == EmitterType::Burst) {
            m_burstTimer += dt;
            if (m_burstTimer >= m_emitter.burstCooldown) {
                m_burstTimer = 0.f;
                toEmit = static_cast<int>(m_emitter.emitRate * 0.3f); // burst amount
            } else {
                toEmit = 0;
            }
        }

        for (int i = 0; i < toEmit; ++i) {
            size_t idx = findDeadParticle();
            if (idx < MAX_PARTICLES) {
                m_particles[idx] = m_emitter.spawn();
            }
        }

        // Update all particles
        m_activeCount = 0;
        float mouseForce = 400.f;

        for (size_t i = 0; i < MAX_PARTICLES; ++i) {
            Particle& p = m_particles[i];
            if (!p.alive) continue;

            // Emitter physics
            m_emitter.applyPhysics(p, dt);

            // Mouse interaction
            if (m_mouseAttract || m_mouseRepel) {
                sf::Vector2f toMouse = m_mousePos - p.position;
                float dist = length(toMouse);
                if (dist > 1.f && dist < 400.f) {
                    sf::Vector2f dir = normalize(toMouse);
                    float strength = mouseForce * (1.f - dist / 400.f);
                    if (m_mouseRepel) strength = -strength * 1.5f;
                    p.velocity += dir * strength * dt;
                }
            }

            p.update(dt);

            // Soft boundary bounce
            float r = p.getRadius();
            if (p.position.x < r)                        { p.position.x = r; p.velocity.x *= -0.5f; }
            if (p.position.x > (float)m_windowW - r)     { p.position.x = (float)m_windowW - r; p.velocity.x *= -0.5f; }
            if (p.position.y < r)                        { p.position.y = r; p.velocity.y *= -0.5f; }
            if (p.position.y > (float)m_windowH - r)     { p.position.y = (float)m_windowH - r; p.velocity.y *= -0.5f; }

            ++m_activeCount;
        }

        // Update vertex array
        updateVertices();
    }

    void draw(sf::RenderTarget& target) const {
        sf::RenderStates states;
        states.texture = &m_glowTexture;
        states.blendMode = sf::BlendAdd; // Additive blending for glow!
        target.draw(m_vertices, states);
    }

private:
    std::vector<Particle> m_particles;
    sf::VertexArray       m_vertices;
    sf::Texture           m_glowTexture;
    Emitter               m_emitter;

    unsigned int m_windowW, m_windowH;
    float  m_emitAccum  = 0.f;
    float  m_burstTimer = 0.f;
    size_t m_activeCount = 0;
    size_t m_nextDead = 0;

    sf::Vector2f m_mousePos;
    bool m_mouseAttract = false;
    bool m_mouseRepel   = false;

    size_t findDeadParticle() {
        // Search from last known dead particle index
        for (size_t i = 0; i < MAX_PARTICLES; ++i) {
            size_t idx = (m_nextDead + i) % MAX_PARTICLES;
            if (!m_particles[idx].alive) {
                m_nextDead = (idx + 1) % MAX_PARTICLES;
                return idx;
            }
        }
        return MAX_PARTICLES; // all alive
    }

    void updateVertices() {
        for (size_t i = 0; i < MAX_PARTICLES; ++i) {
            size_t vi = i * 4;
            const Particle& p = m_particles[i];
            if (!p.alive) {
                // Degenerate quad (invisible)
                for (int j = 0; j < 4; ++j) {
                    m_vertices[vi + j].position = sf::Vector2f(0.f, 0.f);
                    m_vertices[vi + j].color = sf::Color::Transparent;
                }
                continue;
            }

            float r = p.getRadius();
            sf::Color col = p.getColor();

            // Speed-based brightness boost
            float spd = length(p.velocity);
            float boost = clamp(spd / 300.f, 0.f, 1.f);
            col.r = static_cast<sf::Uint8>(std::min(255.f, col.r + boost * 80.f));
            col.g = static_cast<sf::Uint8>(std::min(255.f, col.g + boost * 80.f));
            col.b = static_cast<sf::Uint8>(std::min(255.f, col.b + boost * 80.f));

            // Quad corners (billboard)
            m_vertices[vi + 0].position = p.position + sf::Vector2f(-r, -r);
            m_vertices[vi + 1].position = p.position + sf::Vector2f( r, -r);
            m_vertices[vi + 2].position = p.position + sf::Vector2f( r,  r);
            m_vertices[vi + 3].position = p.position + sf::Vector2f(-r,  r);

            // Texture coords
            float ts = static_cast<float>(m_glowTexture.getSize().x);
            m_vertices[vi + 0].texCoords = sf::Vector2f(0.f, 0.f);
            m_vertices[vi + 1].texCoords = sf::Vector2f(ts,  0.f);
            m_vertices[vi + 2].texCoords = sf::Vector2f(ts,  ts);
            m_vertices[vi + 3].texCoords = sf::Vector2f(0.f, ts);

            for (int j = 0; j < 4; ++j)
                m_vertices[vi + j].color = col;
        }
    }

    void createGlowTexture(unsigned int size) {
        sf::Image img;
        img.create(size, size, sf::Color::Transparent);
        float center = size / 2.f;
        for (unsigned int y = 0; y < size; ++y) {
            for (unsigned int x = 0; x < size; ++x) {
                float dx = (float)x - center;
                float dy = (float)y - center;
                float dist = std::sqrt(dx * dx + dy * dy) / center;
                if (dist > 1.f) dist = 1.f;
                // Gaussian-like falloff
                float alpha = std::exp(-dist * dist * 3.f);
                // Bright center
                float brightness = std::exp(-dist * dist * 6.f);
                sf::Uint8 a = static_cast<sf::Uint8>(alpha * 255);
                sf::Uint8 b = static_cast<sf::Uint8>(brightness * 200 + 55);
                img.setPixel(x, y, sf::Color(b, b, b, a));
            }
        }
        m_glowTexture.loadFromImage(img);
        m_glowTexture.setSmooth(true);
    }
};
