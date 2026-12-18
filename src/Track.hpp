// Bird Racer by Syed Musab | MIT License
#pragma once

#include <raylib.h>
#include <vector>

struct Sample {
    Vector3 position;
    Vector3 tangent;
    Vector3 right;

    Vector3 offset(float side, float height) const;
};

enum class Kind { Ring, Gate, Pickup, Tree, Rock, Cliff, Finish, Obstacle };

enum class Powerup { None, Shield, Boost, Dirt, Teleport, Magnet, Pulse };

inline const char* itemName(Powerup item) {
    constexpr const char* names[]{"EMPTY","SHIELD","BOOST","DIRT","TELEPORT","MAGNET","PULSE"};
    return names[int(item)];
}

inline Color itemColor(Powerup item) {
    constexpr Color colors[]{GRAY,{83,243,255,255},{255,244,181,255},{210,135,81,255},
                             {191,159,255,255},{255,91,112,255},{91,255,190,255}};
    return colors[int(item)];
}

struct Dirt {
    float distance, side, height;
    float life = 10;
    float slow = 2;
};

struct Feature {
    Kind kind;
    float distance;
    float side;
    float height;
    float radius;
    Color color = WHITE;
    Powerup item = Powerup::None;
    int number = 0;
    int cluster = 0;
};

class Track {
public:
    enum Course { Forest, Village, Ridge, Aurora, Cavern, Jungle, Antarctica, Lava, Sakura, Dunes, Count };
    inline static constexpr const char* names[]{"Forest River","Alpine Village","Ridge Pass","Arctic Night","Ice Tunnels",
        "Jungle Run","Antarctica","Lava Falls","Sakura Bay","Sunset Dunes"};
    Vector2 map[121]{};
    Vector2 mapMin{},mapMax{};
    std::vector<Vector2> mapRings,checkpoints;
    int ringCount = 0;
    std::vector<Dirt> dirt;
    explicit Track(int course = Forest, bool trial = false, int difficulty = 1);
    int id() const { return route; }
    Sample sample(float distance) const;
    float length() const { return path.back().distance; }
    const char* name() const { return names[route]; }
    bool night() const { return route == Aurora || route == Cavern; }
    const std::vector<Feature>& features() const { return objects; }

    static constexpr float width = 27.0f;
    static constexpr float ceiling = 42.0f;

private:
    struct Node {
        float distance;
        Vector3 position;
    };

    int route;
    std::vector<Node> path;
    std::vector<Feature> objects;
};
