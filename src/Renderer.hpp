// Bird Racer by Syed Musab | MIT License
#pragma once

#include "AI.hpp"
#include "Post.hpp"
#include <array>

void drawItem(Powerup item,int x,int y);

class Renderer {
public:
    Renderer();
    const Camera3D& getCamera() const { return camera; }
    RenderTexture2D target{};
    bool scenic = false, multiplayer = false;
    float baseFov = 58;
    bool reduced = false;
    const Pose* ghost = nullptr;
    void shot(const Track& track, Pose pose, Camera3D view, float time);
    bool high=true;
    bool aa = true, reflections = true, bloom = true;
    ~Renderer();
    Color body{243,248,255,255}, wings{161,186,213,255}, scarf{172,17,62,255};
    float span=1;
    Species species=Species::Neutral;
    float headSize=.34f, bill=.21f;
    void reset(const Track& track, const Bird& bird);
    void update(const Track& track, const Bird& bird, float dt);
    void draw(const Track& track, const Bird& bird, float alpha, const Field* field);
    void releaseReflection();
    void burst(const Track& track, const Bird& bird);
    int particleCount() const { return count; }

private:
    struct Effect {
        explicit Effect(const char* fragment);
        ~Effect();
        Effect(const Effect&) = delete;
        Effect& operator=(const Effect&) = delete;
        void begin(float seconds, const Track& track, Vector3 eye) const;
        void end() const;

        Shader shader{};
        int route, mist, sunlight, skyTop, lakeColor, fogAmount, reflectOn, mirrorMap;
        int clock = -1, night = -1, eyePos = -1;
    };

    struct Spark {
        Vector3 pos, velocity;
        float life, duration;
        Color color;
    };

    struct Trail {
        Vector3 tips[2];
    };

    mutable Post post;
    Effect water, sky, terrain, glow;
    RenderTexture2D reflection{};
    bool triedMirror = false;
    std::array<Spark, 256> sparks{};
    std::array<Trail, 48> history{};
    int count = 0, head = 0, samples = 0;
    float launch = 0;
    Camera3D previous{}, camera{};
    Vector3 velocity{}, aimVelocity{};
    float phase = 0;

    void effects(const Bird& bird, const Sample& s, Pose pose, Camera3D view) const;
};
