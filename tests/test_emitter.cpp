#include "TestFramework.h"

#include "Emitter.h"
#include "MathUtils.h"
#include "Random.h"

#include <string>

void testEmitter() {
    CHECK(std::string(emitterName(EmitterType::Vortex)) == "Vortex");
    CHECK(std::string(paletteName(ColorPalette::MatrixGreen)) == "Matrix Green");
    CHECK(std::string(physicsName(PhysicsMode::ZeroG)) == "Zero-G");
    CHECK_NEAR(paletteHueRange(ColorPalette::Rainbow), 0.f, 0.0001f);

    seedRng(7);
    Emitter point;
    point.position = sf::Vector2f(100.f, 80.f);
    point.type = EmitterType::Point;
    point.physics = PhysicsMode::Normal;
    point.spread = 40.f;
    const Particle spawned = point.spawn();
    CHECK(spawned.alive);
    CHECK_NEAR(spawned.position.x, 100.f, 0.0001f);
    CHECK_NEAR(spawned.position.y, 80.f, 0.0001f);
    CHECK(spawned.lifetime > 0.f);
    CHECK(length(spawned.velocity) > 0.f);

    Emitter defaultPoint;
    CHECK_NEAR(defaultPoint.spread, 360.f, 0.0001f);
    CHECK_NEAR(spawned.acceleration.y, 120.f, 0.0001f);

    Emitter ring;
    ring.position = sf::Vector2f(0.f, 0.f);
    ring.type = EmitterType::Ring;
    ring.ringRadius = 50.f;
    ring.physics = PhysicsMode::ZeroG;
    const Particle rp = ring.spawn();
    const float dist = length(rp.position);
    CHECK(dist > 40.f && dist < 60.f);
    CHECK_NEAR(rp.acceleration.x, 0.f, 0.0001f);
    CHECK_NEAR(rp.acceleration.y, 0.f, 0.0001f);

    Emitter line;
    line.position = sf::Vector2f(200.f, 300.f);
    line.type = EmitterType::Line;
    line.lineLength = 100.f;
    const Particle lp = line.spawn();
    CHECK(lp.position.x >= 150.f && lp.position.x <= 250.f);
    CHECK_NEAR(lp.position.y, 300.f, 0.0001f);
    CHECK(lp.velocity.y < 0.f);

    Emitter burst;
    burst.type = EmitterType::Burst;
    burst.particleLife = 2.f;
    const Particle bp = burst.spawn();
    CHECK(bp.lifetime < 2.f * 1.3f * 0.6f + 0.001f);

    Emitter vortex;
    vortex.position = sf::Vector2f(10.f, 10.f);
    vortex.type = EmitterType::Vortex;
    vortex.physics = PhysicsMode::Swirl;
    Particle vp = vortex.spawn();
    vortex.applyPhysics(vp);
    CHECK(vp.alive);
    CHECK(length(vp.acceleration) > 0.f);

    Emitter repel;
    repel.position = sf::Vector2f(0.f, 0.f);
    repel.physics = PhysicsMode::Repel;
    Particle far;
    far.alive = true;
    far.position = sf::Vector2f(40.f, 0.f);
    repel.applyPhysics(far);
    CHECK(far.acceleration.x > 0.f);
}
