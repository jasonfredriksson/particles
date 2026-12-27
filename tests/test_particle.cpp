#include "TestFramework.h"

#include "Particle.h"

void testParticle() {
    Particle p;
    CHECK(!p.alive);

    p.alive = true;
    p.lifetime = 1.f;
    p.age = 0.f;
    p.velocity = sf::Vector2f(10.f, 0.f);
    p.acceleration = sf::Vector2f(0.f, 0.f);
    p.drag = 1.f;
    p.position = sf::Vector2f(0.f, 0.f);

    p.update(0.25f);
    CHECK(p.alive);
    CHECK_NEAR(p.age, 0.25f, 0.0001f);
    CHECK_NEAR(p.position.x, 2.5f, 0.0001f);
    CHECK_NEAR(p.normalizedAge(), 0.25f, 0.0001f);

    p.update(0.80f);
    CHECK(!p.alive);
    CHECK_NEAR(p.normalizedAge(), 1.f, 0.0001f);

    Particle fade;
    fade.alive = true;
    fade.lifetime = 1.f;
    fade.age = 0.f;
    fade.hue = 180.f;
    const sf::Color start = fade.getColor();
    CHECK(start.a == 0);

    fade.age = 0.05f;
    const sf::Color fadedIn = fade.getColor();
    CHECK(fadedIn.a > 200);

    fade.age = 0.99f;
    const sf::Color end = fade.getColor();
    CHECK(end.a < 20);

    Particle sized;
    sized.size = 4.f;
    sized.lifetime = 1.f;
    sized.age = 0.f;
    CHECK(sized.getRadius() < sized.size);
    sized.age = 0.1f;
    CHECK(sized.getRadius() > sized.size);
    sized.age = 1.f;
    CHECK_NEAR(sized.getRadius(), 0.f, 0.0001f);

    // Frame-rate independent drag: two 1/120 s steps should match one 1/60 s step.
    Particle a;
    a.alive = true;
    a.lifetime = 10.f;
    a.drag = 0.9f;
    a.velocity = sf::Vector2f(100.f, 0.f);
    a.update(1.f / 120.f);
    a.update(1.f / 120.f);

    Particle b;
    b.alive = true;
    b.lifetime = 10.f;
    b.drag = 0.9f;
    b.velocity = sf::Vector2f(100.f, 0.f);
    b.update(1.f / 60.f);

    CHECK_NEAR(a.velocity.x, b.velocity.x, 0.001f);
}
