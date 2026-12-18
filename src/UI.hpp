// Bird Racer by Syed Musab | MIT License
#pragma once

#include "AI.hpp"
#include <deque>
#include <string>
#include "MenuInput.hpp"
#include "Audio.hpp"

enum class Screen { HOME, MODE_SELECT, CHARACTER_SELECT, TRACK_SELECT, RACING, RESULTS, SETTINGS, CREDITS, PAUSED };
enum class Action { None, Start, Resume, Menu, Back, ChangeBird, ChangeTrack };

struct RaceView {
    const Track& track;
    const Bird& bird;
    Field field;
    const AI& forecast;
    double time;
    float topSpeed;
    int particles;
    int player = 0;
    double finish = 0;
};

class UI {
public:
    explicit UI(Audio& audio);
    ~UI();
    UI(const UI&) = delete;
    UI& operator=(const UI&) = delete;

    Action controls(Screen screen);
    config::Ratings ratings() const;
    static config::Ratings stats(int index);
    void reset();
    void dress(class Renderer& renderer) const;
    void notice(const char* text, bool status = false);
    void tick(float dt);
    void select(Renderer& renderer, int player = 0, int total = 1, bool trial = false);
    void hud(const RaceView& race, float countdown) const;
    void pause() const;
    void results(const RaceView& race) const;
    void debug(const RaceView& race, double dt, int steps) const;

    double best[Track::Count]{};
    int record = -1;
    bool cup = false, finalRound = false;
    MenuInput pad;
    float music = .35f;
    int selected = 0;
    float volume[2]{.8f,1.f};
    int course = Track::Jungle;
    bool countdown = true;
    int difficulty = 1;

private:
    struct Message {
        std::string text;
        float remaining = 0;
    };

    RenderTexture2D preview{};
    bool triedPreview = false;
    Audio& audio;
    int hover = -1;
    double lastTick = -1;

    int focus = 0;
    int drag = -1;
    Vector2 mouse{};

    std::deque<Message> messages[2];

    int rings = 0;
    int cached = -1;
    void callouts(int x) const;
};
