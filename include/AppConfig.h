#pragma once

#include <cstddef>

namespace Config {
constexpr unsigned int DefaultWindowWidth  = 1280;
constexpr unsigned int DefaultWindowHeight = 720;
constexpr unsigned int MinWindowWidth      = 640;
constexpr unsigned int MinWindowHeight     = 360;
constexpr std::size_t  MaxParticles        = 50000;
constexpr float        DragReferenceHz     = 60.f;
constexpr float        MaxDeltaSeconds     = 1.f / 30.f;
constexpr float        DefaultEmitRate     = 300.f;
constexpr float        DefaultSpeed        = 180.f;
constexpr float        MinEmitRate         = 10.f;
constexpr float        MaxEmitRate         = 5000.f;
constexpr float        MinSpeed            = 20.f;
constexpr float        MaxSpeed            = 800.f;
}
