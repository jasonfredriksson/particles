#include "ParticleSystem.h"

#include "MathUtils.h"

#include <algorithm>
#include <cmath>

ParticleSystem::ParticleSystem(unsigned int windowW, unsigned int windowH)
    : m_windowW(windowW), m_windowH(windowH)
{
    m_particles.resize(MAX_PARTICLES);
    m_live.reserve(MAX_PARTICLES);
    m_free.reserve(MAX_PARTICLES);
    for (std::size_t i = MAX_PARTICLES; i-- > 0;) {
        m_free.push_back(i);
    }
    m_vertices.setPrimitiveType(sf::Quads);
}

void ParticleSystem::setBounds(unsigned int windowW, unsigned int windowH) {
    m_windowW = std::max(1u, windowW);
    m_windowH = std::max(1u, windowH);
}

void ParticleSystem::clear() {
    for (Particle& p : m_particles) {
        p.alive = false;
    }
    m_live.clear();
    m_free.clear();
    for (std::size_t i = MAX_PARTICLES; i-- > 0;) {
        m_free.push_back(i);
    }
    m_emitAccum = 0.f;
    m_burstTimer = 0.f;
    m_vertices.clear();
}

bool ParticleSystem::spawnOne() {
    if (m_free.empty()) return false;
    const std::size_t idx = m_free.back();
    m_free.pop_back();
    m_particles[idx] = m_emitter.spawn();
    m_live.push_back(idx);
    return true;
}

void ParticleSystem::update(float dt) {
    if (dt <= 0.f) return;

    int toEmit = 0;
    if (m_emitter.type == EmitterType::Burst) {
        m_burstTimer += dt;
        if (m_burstTimer >= m_emitter.burstCooldown) {
            m_burstTimer = 0.f;
            toEmit = std::max(1, static_cast<int>(m_emitter.emitRate * 0.3f));
        }
    } else {
        m_emitAccum += m_emitter.emitRate * dt;
        toEmit = static_cast<int>(m_emitAccum);
        m_emitAccum -= static_cast<float>(toEmit);
    }

    for (int i = 0; i < toEmit; ++i) {
        if (!spawnOne()) break;
    }

    constexpr float mouseForce = 400.f;
    constexpr float mouseRadius = 400.f;
    const float maxX = static_cast<float>(m_windowW);
    const float maxY = static_cast<float>(m_windowH);

    for (std::size_t liveIndex = 0; liveIndex < m_live.size();) {
        const std::size_t idx = m_live[liveIndex];
        Particle& p = m_particles[idx];

        m_emitter.applyPhysics(p);

        if (m_mouseAttract || m_mouseRepel) {
            const sf::Vector2f toMouse = m_mousePos - p.position;
            const float dist = length(toMouse);
            if (dist > 1.f && dist < mouseRadius) {
                const sf::Vector2f dir = normalize(toMouse);
                float strength = mouseForce * (1.f - dist / mouseRadius);
                if (m_mouseRepel) strength = -strength * 1.5f;
                p.velocity += dir * strength * dt;
            }
        }

        p.update(dt);

        if (!p.alive) {
            m_live[liveIndex] = m_live.back();
            m_live.pop_back();
            m_free.push_back(idx);
            continue;
        }

        const float r = p.getRadius();
        if (p.position.x < r) {
            p.position.x = r;
            p.velocity.x *= -0.5f;
        }
        if (p.position.x > maxX - r) {
            p.position.x = maxX - r;
            p.velocity.x *= -0.5f;
        }
        if (p.position.y < r) {
            p.position.y = r;
            p.velocity.y *= -0.5f;
        }
        if (p.position.y > maxY - r) {
            p.position.y = maxY - r;
            p.velocity.y *= -0.5f;
        }

        ++liveIndex;
    }

    updateVertices();
}

void ParticleSystem::draw(sf::RenderTarget& target) {
    ensureGlowTexture();
    sf::RenderStates states;
    states.texture = m_glowReady ? &m_glowTexture : nullptr;
    states.blendMode = sf::BlendAdd;
    target.draw(m_vertices, states);
}

void ParticleSystem::updateVertices() {
    m_vertices.resize(m_live.size() * 4);
    const float ts = m_glowReady ? static_cast<float>(m_glowTexture.getSize().x) : 64.f;

    for (std::size_t i = 0; i < m_live.size(); ++i) {
        const Particle& p = m_particles[m_live[i]];
        const std::size_t vi = i * 4;
        const float r = p.getRadius();
        sf::Color col = p.getColor();

        const float spd = length(p.velocity);
        const float boost = clamp(spd / 300.f, 0.f, 1.f);
        col.r = static_cast<sf::Uint8>(std::min(255.f, col.r + boost * 80.f));
        col.g = static_cast<sf::Uint8>(std::min(255.f, col.g + boost * 80.f));
        col.b = static_cast<sf::Uint8>(std::min(255.f, col.b + boost * 80.f));

        m_vertices[vi + 0].position = p.position + sf::Vector2f(-r, -r);
        m_vertices[vi + 1].position = p.position + sf::Vector2f( r, -r);
        m_vertices[vi + 2].position = p.position + sf::Vector2f( r,  r);
        m_vertices[vi + 3].position = p.position + sf::Vector2f(-r,  r);

        m_vertices[vi + 0].texCoords = sf::Vector2f(0.f, 0.f);
        m_vertices[vi + 1].texCoords = sf::Vector2f(ts,  0.f);
        m_vertices[vi + 2].texCoords = sf::Vector2f(ts,  ts);
        m_vertices[vi + 3].texCoords = sf::Vector2f(0.f, ts);

        for (int j = 0; j < 4; ++j) {
            m_vertices[vi + j].color = col;
        }
    }
}

void ParticleSystem::ensureGlowTexture() {
    if (!m_glowReady) {
        createGlowTexture(64);
    }
}

void ParticleSystem::createGlowTexture(unsigned int size) {
    sf::Image img;
    img.create(size, size, sf::Color::Transparent);
    const float center = size / 2.f;
    for (unsigned int y = 0; y < size; ++y) {
        for (unsigned int x = 0; x < size; ++x) {
            const float dx = static_cast<float>(x) - center;
            const float dy = static_cast<float>(y) - center;
            float dist = std::sqrt(dx * dx + dy * dy) / center;
            if (dist > 1.f) dist = 1.f;
            const float alpha = std::exp(-dist * dist * 3.f);
            const float brightness = std::exp(-dist * dist * 6.f);
            const auto a = static_cast<sf::Uint8>(alpha * 255.f);
            const auto b = static_cast<sf::Uint8>(brightness * 200.f + 55.f);
            img.setPixel(x, y, sf::Color(b, b, b, a));
        }
    }
    m_glowReady = m_glowTexture.loadFromImage(img);
    if (m_glowReady) {
        m_glowTexture.setSmooth(true);
        // Texture size is now known; refresh UVs on the next vertex update.
        updateVertices();
    }
}
