// Bird Racer by Syed Musab | MIT License
#pragma once

#include "Renderer.hpp"
#include "UI.hpp"
#include <deque>
#include <string>

struct Keys {
    int code[22]{KEY_W,KEY_S,KEY_A,KEY_D,KEY_LEFT_SHIFT,KEY_SPACE,KEY_LEFT_CONTROL,KEY_G,KEY_Q,KEY_E,KEY_F,
                 KEY_UP,KEY_DOWN,KEY_LEFT,KEY_RIGHT,KEY_RIGHT_SHIFT,KEY_ENTER,KEY_RIGHT_CONTROL,KEY_K,KEY_COMMA,KEY_PERIOD,KEY_SLASH};
    void bind(int index,int key);
    std::string label(int index) const;
};

enum class Scheme { Keys, Arrows, Pad };

struct Player : Bird {
    Player(Audio& sound, int index, int character);
    ~Player();
    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    Keys keys;
    Scheme scheme;
    int pad;
    config::Ratings ratings;
    BirdInput input{};
    bool drafting = false;
    bool drifting = false;
    bool waitEnter = false, waitA = false;
    Renderer view;
    UI hud;
    RenderTexture2D panel{};
    double finish = 0;
    std::deque<Pose> ending;
    float peak = 0;

    Vector3 position(const Track& track) const;
    const Camera3D& camera() const { return view.getCamera(); }
    float boostMeter() const { return energy; }
    void readKeys(bool solo);
};

class Game {
public:
    explicit Game(const char* configFile = nullptr);
    ~Game();
    bool quit = false;
    void frame(double dt);

private:
    friend void testModes();
    Screen state = Screen::HOME;
    Audio audio;
    UI ui{audio};
    Track track;
    Track sky{Track::Village};
    Bird demo;
    Renderer scene;
    std::deque<Player> players;
    AI field, forecast;
    int count = 1, choosing = 0;
    Keys keys;
    bool binding = false, listening = false, firstRace = true, showKeys = false;
    int keyRow = 0, keyPlayer = 0;
    void keyMenu();
    void keyTable(int x,int y);
    void hints(int player) const;
    int points[8]{}, round = 0, firstTrack = 0;
    void standings();
    void finishRace();
    std::vector<Pose> run, replay;
    Pose ghost;
    double trial = 0;
    int ticks = 0;
    void loadReplay();
    void updateReplay();
    int mode = 0, bots = 5;
    int picks[config::maxPlayers]{0,1,2,3};
    int cursor = 0, slider = -1;
    int countdown = 0;
    int intro=0, replayTick=0;
    bool finishReplay=true;
    void cinematic();
    void beginCountdown();
    bool raceStats = false;
    double statsUntil = 0;
    bool statsVisible() const;
    bool panelError = false;
    int missingPad = 0;
    Screen next = Screen::HOME;
    int result = 0;
    void enter();
    float brightness = .5f;
    int fps = 60;
    bool fullscreen = true;
    RenderTexture2D canvas{};
    void toggleScreen();
    void setRate(int rate);
    float fade = 0, scroll = 0, clock = 0;
    double elapsed = 0, accumulator = 0, forecastTime = 0;
    double oldBest[Track::Count]{};
    std::string path;

    void go(Screen next);
    void back();
    void start();
    void checkPads();
    void controls();
    void step();
    void items();
    void fly(Player& p);
    Field rivals(int index) const;
    void estimate();
    void drawRace(int steps, double dt);
    void menu(float dt);
    void modes(bool active);
    void settings();
    void background(float dt);
    void save();
};
