#include "TestFramework.h"

#include "MathUtils.h"
#include "Random.h"

void testMath() {
    CHECK_NEAR(lerp(0.f, 10.f, 0.25f), 2.5f, 0.0001f);
    CHECK_NEAR(clamp(5.f, 0.f, 3.f), 3.f, 0.0001f);
    CHECK_NEAR(clamp(-2.f, 0.f, 3.f), 0.f, 0.0001f);

    const sf::Vector2f n = normalize(sf::Vector2f(3.f, 4.f));
    CHECK_NEAR(n.x, 0.6f, 0.0001f);
    CHECK_NEAR(n.y, 0.8f, 0.0001f);

    const sf::Vector2f zero = normalize(sf::Vector2f(0.f, 0.f));
    CHECK_NEAR(zero.x, 0.f, 0.0001f);
    CHECK_NEAR(zero.y, 0.f, 0.0001f);

    const sf::Color red = hsvToRgb(0.f, 1.f, 1.f, 1.f);
    CHECK(red.r == 255);
    CHECK(red.g == 0);
    CHECK(red.b == 0);
    CHECK(red.a == 255);

    const sf::Color wrapped = hsvToRgb(-120.f, 1.f, 1.f, 1.f);
    const sf::Color blueish = hsvToRgb(240.f, 1.f, 1.f, 1.f);
    CHECK(wrapped.r == blueish.r);
    CHECK(wrapped.g == blueish.g);
    CHECK(wrapped.b == blueish.b);

    seedRng(12345);
    const float a = randFloat(0.f, 1.f);
    const float b = randFloat(0.f, 1.f);
    seedRng(12345);
    CHECK_NEAR(randFloat(0.f, 1.f), a, 0.000001f);
    CHECK_NEAR(randFloat(0.f, 1.f), b, 0.000001f);
    CHECK(randInt(4, 4) == 4);
}
