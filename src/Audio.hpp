// Bird Racer by Syed Musab | MIT License
#pragma once

#include <raylib.h>
#include <array>

enum class Cue { Center, Clip, Launch, Roll, Shield, Finish, Click, Hover,
                 Boost, Drift, Collision, Countdown, Engine, Count };

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void play(Cue cue, float pitch = 1);
    void engine(int index, float speed, int players);
    void setLevels(float master, float effects);
    void pause(bool paused);
    void stopRace();
    void music(float volume, bool racing, float dt);

private:
    struct Voice {
        Sound sound{};
        bool paused = false;
        float gain = 1;
    };
    struct Pool {
        Sound source{};
        std::array<Voice, 6> voices{};
        int next = 0;
    };
    struct Track {
        Music stream{};
        Sound fallback{};
        float gain = 0;
    };
    std::array<Pool, int(Cue::Count)> pools{};
    static constexpr int count = 5;
    Track songs[count]{};
    int order[count]{};
    int available = 0, left = 0, current = -1;
    bool inRace = false;
    void nextSong();
    float duck = 0;
    bool ready = false;
    bool ownsDevice = false;
    float sfx = 1;
};
