// Bird Racer by Syed Musab | MIT License
#pragma once

#include <algorithm>
#include <array>

enum class Species { Neutral, Owl, Falcon, Eagle, Kingfisher, Sparrow, Hummingbird,
                     Raven, Phoenix, Albatross, Pelican };

namespace config {

inline constexpr int maxPlayers = 4;
inline constexpr int maxBots = 7;

struct Timing {
    double step = 1.0 / 120.0;
    double maxFrameTime = 0.1;
    int maxSteps = 12;
};

struct Ratings {
    int speed = 3;
    int acceleration = 3;
    int handling = 3;
    int capacity = 3;
    int drift = 3;
    int weight = 3;
    Species species = Species::Neutral;
};

struct Multipliers {
    float speed, acceleration, handling, capacity, drift, weight;
};

struct StatScale {
    constexpr Multipliers map(Ratings r) const {
        return {
            1.f + .05f*(r.speed-3) + (r.species == Species::Albatross ? .045f : 0.f),
            1.f + .19f*(r.acceleration-3),
            1.f + .16f*(r.handling-3),
            1.f + .17f*(r.capacity-3) + (r.species == Species::Pelican ? .32f : 0.f),
            1.f + .2f*(r.drift-3),
            1.f + .16f*(r.weight-3)
        };
    }
};

// Metres, seconds and degrees. Energy uses a 0 to 1 scale.
struct Physics {
    float cruiseSpeed = 32.0f;
    float minSpeed = 12.0f;
    float maxSpeed = 58.0f;
    float acceleration = 16.0f;
    float dragPerSecond = 0.5f;
    float gravity = 9.81f;
    float pitchRate = 95.0f;
    float yawRate = 110.0f;
    float bankRate = 210.0f;
    float maxPitch = 70.0f;
    float maxBank = 62.0f;
    float assistLevelRate = 40.0f;
    float collisionRadius = 0.65f;
    float rollDuration = 0.48f;
    float rollCooldown = 1.2f;
    float rollDistance = 5.0f;
};

struct Boost {
    float extraSpeed = 18.0f;
    float acceleration = 36.0f;
    float drainPerSecond = 0.32f;
    float refillPerSecond = 0.08f;
    float refillDelay = 0.8f;
};

struct ChaseCamera {
    float distance = 7.35f;
    float height = 1.84f;
    float lookAhead = 12.0f;
    float followRate = 9.0f;
    float bankFraction = 0.18f;
    float fov = 58.0f;
    float boostFov = 63.0f;
};

struct Shield {
    int maxHits = 1;
    float duration = 6.0f;
    float hitGrace = 0.8f;
};

struct Slipstream {
    float minGap = 2.0f;
    float maxGap = 25.0f;
    float radius = 4.0f;
    float buildRate = 0.85f;
    float decayRate = 1.4f;
    float minHeadingDot = 0.9f;
    float extraSpeed = 4.0f;
    float refillPerSecond = 0.16f;
};

struct Rings {
    float assistRange = 62.0f;
    float coneDegrees = 26.0f;
    float magnet = 0.36f;
    float innerRadius = 4.5f;
    float tubeRadius = 0.22f;
    float energyReward = 0.25f;
    float respawnTime = 4.0f;
};

struct RubberBand {
    float strength = 0.08f;
    float catchUpRatio = 1.25f;
    float deadZone = 12.0f;
    float fullEffectGap = 140.0f;
};

// Packed RGBA for Raylib's GetColor().
struct Colors {
    unsigned int sky = 0x79CEFFFF;
    unsigned int horizon = 0xFFF0CFFF;
    unsigned int ground = 0x477B66FF;
    unsigned int player = 0xFF6847FF;
    unsigned int ring = 0xFFDA52FF;
    unsigned int boost = 0x32F5D2FF;
    unsigned int shield = 0x65ACFF99;
    unsigned int panel = 0x0C1831DC;
    unsigned int text = 0xF5FAFFFF;
    unsigned int warning = 0xFF526BFF;
};

inline constexpr Timing timing{};
inline constexpr StatScale stats{};
inline constexpr Physics physics{};
inline constexpr Boost boost{};
inline constexpr ChaseCamera camera{};
inline constexpr Shield shield{};
inline constexpr Slipstream slipstream{};
inline constexpr Rings rings{};
inline constexpr RubberBand rubberBand{};
inline constexpr Colors colors{};

} // namespace config
