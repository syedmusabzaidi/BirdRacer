// Bird Racer by Syed Musab | MIT License
#include "AI.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>

namespace {
struct Style {
    const char* name;
    Color color;
    float pace, lane, noise, burst, rest, reserve;
};

constexpr Style styles[] = {
    {"Ember", {255,180,48,255}, 1.018f, -7, 0.60f, 1.55f, 3.2f, 0.50f},
    {"Frost", {76,213,255,255}, 1.006f,  4, 0.85f, 0.90f, 2.0f, 0.34f},
    {"Iris",  {200,125,255,255},0.995f, -3, 1.10f, 2.20f, 4.1f, 0.72f},
    {"Moss",  {142,237,83,255}, 0.980f,  8, 1.40f, 1.20f, 3.0f, 0.42f},
    {"Coral", {255,100,159,255},0.968f,  1, 1.65f, 0.65f, 1.8f, 0.28f},
    {"Skye", {96,161,255,255}, 1.01f, -10, .95f, 1.3f, 3.1f, .43f},
    {"Gold", {255,226,95,255}, .99f, 11, 1.2f, 1.7f, 3.4f, .56f}
};

float band(float gap, int level) {
    const auto& b = config::rubberBand;
    float x = std::clamp((std::abs(gap) - b.deadZone) /
                         (b.fullEffectGap - b.deadZone), 0.0f, 1.0f);
    float amount = b.strength * x * x * (3 - 2*x);
    return 1 + amount * (gap > 0 ? -(1 - 0.12f * level)
                                  : b.catchUpRatio * (0.6f + 0.2f * level));
}
}

AI::AI(int count) : bots(std::clamp(count, 0, config::maxBots)), racers(bots) {
    for (int i = 0; i < bots; ++i) {
        auto& r = racers[i];
        r.name = styles[i].name;
        r.color = styles[i].color;
        r.bird.assist = false;
        r.bird.current.side = styles[i].lane;
        r.bird.current.height = i == 4 ? 3.0f : 0.0f;
        r.wait = 0.45f + i * 0.47f;
    }
}

void AI::update(const Track& track, float playerDistance, int difficulty, double time) {
    difficulty = std::clamp(difficulty,0,2);
    constexpr float dt = static_cast<float>(config::timing.step);
    for (int i = 0; i < bots; ++i) {
        auto& r = racers[i];
        const auto& style = styles[i];
        const Pose& p = r.bird.current;
        if (r.finish > 0) {
            r.bird.update(track, {}, dt);
            continue;
        }

        float t = static_cast<float>(time) + i * 1.73f;
        float lane = style.lane * 0.45f + 2.6f * std::sin(t * 0.86f);
        float height = 1.8f * std::cos(t * 0.73f);
        auto ring = nextFeature(track, p.distance, Kind::Ring);
        auto gate = nextFeature(track, p.distance, Kind::Gate);
        auto goal = gate && (!ring || gate->distance < ring->distance) ? gate : ring;
        if (goal) {
            float distance = goal->distance - p.distance;
            float focus = std::clamp((82 - distance) / 48, 0.0f, 1.0f);
            float error = style.noise * (1.4f - 0.2f * difficulty);
            lane = goal->side+error*std::sin(2.1f*t)+.1f*lane;
            height += focus * (goal->height + error * std::cos(1.7f*t) - height);
        } else lane=p.side;
        auto steer = [&](float offset, float angle) {
            float target = std::atan2(offset, 13.0f) * RAD2DEG;
            return std::clamp((target - angle) / 14, -1.0f, 1.0f);
        };
        BirdInput input;
        input.yaw = steer(lane - p.side, p.yaw);
        input.pitch = steer(height - p.height, p.pitch);
        r.wait -= dt;
        if (r.wait <= 0 && r.bird.energy >= style.reserve*(1.1f-.30f*difficulty)) {
            r.boostLeft = style.burst;
            r.wait = style.burst + style.rest*(1.15f-.38f*difficulty) + 0.4f * std::sin(t);
        }
        input.boost = r.boostLeft > 0;
        r.boostLeft -= dt;
        float goalPace = playerDistance >= track.length() ? 1.0f :
                         band(p.distance - playerDistance, difficulty);
        r.correction += (goalPace - r.correction) * dt * 1.5f;
        constexpr float pace[] = {1.08f, 1.21f, 1.255f};
        input.pace = style.pace * pace[difficulty] * r.correction;
        r.bird.update(track, input, dt);
        if (p.distance >= track.length())
            r.finish = time + r.bird.finishFraction * config::timing.step;
    }
}

Field::Field(const AI& ai) : bots(ai.bots) {
    for (const auto& r : ai.racers)
        racers[count++]={&r.bird,r.name,r.color,r.finish,r.correction};
}

int AI::leader(const Bird& player) const {
    return Field(*this).leader(player);
}

int AI::place(const Bird& player, double finish) const {
    return Field(*this).place(player,finish);
}

int Field::leader(const Bird& player) const {
    const auto& w = config::slipstream;
    const auto& p = player.current;
    int result = -1;
    float nearest = w.maxGap;
    for (int i = 0; i < count; ++i) {
        const auto& q = racers[i].bird->current;
        float gap = q.distance - p.distance;
        if (racers[i].finish || gap < w.minGap || gap > nearest) continue;
        if (std::hypot(q.side - p.side, q.height - p.height) > w.radius) continue;
        float alignment = std::cos((q.yaw - p.yaw) * DEG2RAD) *
                          std::cos((q.pitch - p.pitch) * DEG2RAD);
        if (alignment < w.minHeadingDot) continue;
        nearest = gap;
        result = i;
    }
    return result;
}

int Field::place(const Bird& player, double finish) const {
    int rank = 1;
    for (int i=0;i<count;++i) {
        const auto& r=racers[i];
        if (finish > 0 ? r.finish > 0 && r.finish < finish
                       : r.bird->current.distance > player.current.distance) ++rank;
    }
    return rank;
}
