// Bird Racer by Syed Musab | MIT License
#pragma once

#include "Bird.hpp"
#include <vector>

struct Rival {
    Bird bird;
    const char* name;
    Color color;
    double finish = 0;
    float boostLeft = 0;
    float wait = 0;
    float correction = 1;
};

class AI;

struct Field {
    struct Entry {
        const Bird* bird;
        const char* name;
        Color color;
        double finish;
        float correction;
    };
    Entry racers[config::maxBots+config::maxPlayers]{};
    int bots, count=0;
    Field(const AI& ai);
    int leader(const Bird& player) const;
    int place(const Bird& player, double finish=0) const;
};

class AI {
public:
    explicit AI(int count = 5);
    int bots;
    void update(const Track& track, float playerDistance, int difficulty, double time);
    int leader(const Bird& player) const;
    int place(const Bird& player, double finish = 0) const;
    std::vector<Rival> racers;
};
