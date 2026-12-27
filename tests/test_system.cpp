#include "TestFramework.h"

#include "ParticleSystem.h"
#include "Random.h"

void testSystem() {
    seedRng(99);

    ParticleSystem system(800, 450);
    CHECK(system.getActiveCount() == 0);
    CHECK(system.getCapacity() == ParticleSystem::MAX_PARTICLES);

    Emitter emitter;
    emitter.position = sf::Vector2f(400.f, 225.f);
    emitter.type = EmitterType::Point;
    emitter.emitRate = 120.f;
    emitter.particleLife = 1.0f;
    emitter.physics = PhysicsMode::ZeroG;
    system.setEmitter(emitter);

    system.update(0.5f);
    CHECK(system.getActiveCount() > 0);
    const std::size_t afterHalf = system.getActiveCount();

    system.update(0.5f);
    CHECK(system.getActiveCount() >= afterHalf);

    system.clear();
    CHECK(system.getActiveCount() == 0);

    emitter.type = EmitterType::Burst;
    emitter.emitRate = 100.f;
    emitter.burstCooldown = 0.5f;
    system.setEmitter(emitter);
    system.update(0.2f);
    CHECK(system.getActiveCount() == 0);
    system.update(0.3f);
    CHECK(system.getActiveCount() > 0);

    system.clear();
    emitter.type = EmitterType::Point;
    emitter.emitRate = Config::MaxEmitRate;
    emitter.particleLife = 30.f;
    system.setEmitter(emitter);
    for (int i = 0; i < 40; ++i) {
        system.update(1.f / 30.f);
    }
    CHECK(system.getActiveCount() <= system.getCapacity());

    system.clear();
    emitter.emitRate = 60.f;
    emitter.particleLife = 0.2f;
    system.setEmitter(emitter);
    system.update(0.1f);
    CHECK(system.getActiveCount() > 0);
    system.update(1.0f);
    CHECK(system.getActiveCount() == 0);

    system.setBounds(640, 360);
    system.setMousePos(sf::Vector2f(10.f, 10.f));
    system.setMouseAttract(true);
    emitter.particleLife = 2.f;
    emitter.emitRate = 30.f;
    system.setEmitter(emitter);
    system.update(0.2f);
    CHECK(system.getActiveCount() > 0);
}
