// Bird Racer by Syed Musab | MIT License
#pragma once

#include "Config.hpp"
#include "Track.hpp"


struct BirdInput {
    float pitch = 0;
    float yaw = 0;
    int roll = 0;
    bool boost = false;
    float pace = 1;
    bool drafting = false;
    bool brake = false;
    bool use = false;
};

struct Pose {
    float distance = 0;
    float side = 0;
    float height = 0;
    float pitch = 0;
    float yaw = 0;
    float bank = 0;
    float spin = 0;
};

struct Score {
    int centers = 0;
    int clips = 0;
    int misses = 0;
    int combo = 0;
    int best = 0;

    float accuracy() const;
};

class Bird {
public:
    explicit Bird(config::Ratings ratings = {});
    void update(const Track& track, BirdInput input, float dt);
    Pose pose(float alpha) const;
    bool protectedNow() const { return boosting || rollTime > 0 || shield; }

    Species species;
    float itemTime(float seconds) const;
    void takeHit();
    Pose current;
    Score score;
    float speed;
    float energy = .35f;
    float draft = 0;
    float finishFraction = 1;
    Powerup stored = Powerup::None;
    bool shield = false;
    float charge = 0;
    float burst = 0;
    float pullTime = 0;
    float slow = 0;
    float itemAge = 0;
    float swapDelay = 0;
    bool fast() const { return boosting || burst > 0 || surge > 0 || launch > 0; }
    bool block();
    void swapPlace(Bird& other);
    float cooldown = 0;
    float recovery = 0;
    float impact = 0;
    bool assist = true;
    bool boosting = false;
    const char* event = "";
    float eventTime = 0;
    unsigned eventId = 0;

private:
    config::Multipliers stats;
    Pose previous;
    float cruise;
    float refillDelay = 0;
    float rollTime = 0;
    int rollDir = 0;
    float surge = 0;
    float launch = 0;
    float immunity = 0;
    float stagger = 0;
    float lastPickup = -1;
    float lastGate = -1;

    Vector2 magnet(const Track& track, BirdInput input) const;
    void announce(const char* text);
    void hit(bool heavy);
    void cross(const Feature& object, float error);
};

const Feature* nextFeature(const Track& track, float distance, Kind kind);
