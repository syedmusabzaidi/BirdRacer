// Bird Racer by Syed Musab | MIT License
#include "Game.hpp"
#include "Roster.hpp"
#include <raymath.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <cstdlib>
#include <cstdint>
#include <iomanip>
#include <numeric>
#include <sstream>
#include <string_view>

Player::Player(Audio& sound, int index, int character)
    : Bird(UI::stats(character)), scheme(index == 0 ? Scheme::Keys :
      index == 1 ? Scheme::Arrows : Scheme::Pad), pad(index - 2),
      ratings(UI::stats(character)), hud(sound) {
    hud.selected = character;
    hud.dress(view);
    peak = speed;
}

Player::~Player() {
    if (panel.id) UnloadRenderTexture(panel);
}

Vector3 Player::position(const Track& track) const {
    return track.sample(current.distance).offset(current.side, current.height);
}

void Player::readKeys(bool solo) {
    bool arrows = scheme == Scheme::Arrows;
    bool keyboard = scheme != Scheme::Pad;
    bool use = false, toggle = false;
    bool brake = false;
    input.yaw = input.pitch = 0;
    input.boost = false;
    if (!IsKeyDown(KEY_ENTER)) waitEnter = false;

    if (keyboard) {
        auto k = this->keys.code;
        auto down = [&](int i) {
            auto held = [this](int key) { return (key!=KEY_ENTER || !waitEnter) && IsKeyDown(key); };
            return (!arrows && held(k[i])) || ((solo || arrows) && held(k[i+11]));
        };
        brake = down(6);
        input.yaw = down(3) - down(2);
        input.pitch = down(0) - down(1);
        input.boost = down(5);
        auto pressed = [&](int i) {
            auto tap = [](int key) { return key==KEY_ENTER ? menuEnter() : IsKeyPressed(key); };
            return (!arrows && tap(k[i])) || ((solo || arrows) && tap(k[i+11]));
        };
        use = pressed(4);
        if (pressed(8)) input.roll = -1;
        if (pressed(9)) input.roll = 1;
        toggle = pressed(10);
    }
    if (pad >= 0 && IsGamepadAvailable(pad)) {
        float x = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X);
        float y = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_Y);
        if (std::abs(x) > .15f) input.yaw = x;
        if (std::abs(y) > .15f) input.pitch = -y;

        brake |= IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_TRIGGER_2);
        bool a = IsGamepadButtonDown(pad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        if (!a) waitA = false;
        input.boost |= a && !waitA;
        if (IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_LEFT_TRIGGER_1)) input.roll = -1;
        if (IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_RIGHT_TRIGGER_1)) input.roll = 1;
        use |= IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
        toggle |= IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_RIGHT_FACE_UP);
    }
    input.brake = brake;
    input.pace = brake ? .45f : 1.22f;
    if (brake) input.boost = false;
    if (use && stored != Powerup::None) input.use = true;
    if (toggle) assist = !assist;
}

namespace {
namespace fs = std::filesystem;
constexpr std::uint32_t magic=0x52475242, version=1;

bool replace(std::ofstream& file, const std::string& name) {
    file.close();
    std::error_code ec;
    if (file) fs::rename(name+".tmp",name,ec);
    if (file && !ec) return true;
    TraceLog(LOG_WARNING,"Could not save %s: %s",name.c_str(),ec ? ec.message().c_str() : "write failed");
    fs::remove(name+".tmp",ec);
    if (ec) TraceLog(LOG_WARNING,"Could not clean up temporary file: %s",ec.message().c_str());
    return false;
}

std::string settingsPath() {
    std::string old=std::string(GetApplicationDirectory())+"settings.cfg";
    fs::path dir;
#ifdef _WIN32
    if (auto app=std::getenv("APPDATA")) dir=app;
#elif defined(__APPLE__)
    if (auto home=std::getenv("HOME")) dir=fs::path(home)/"Library/Application Support";
#else
    if (auto xdg=std::getenv("XDG_CONFIG_HOME")) dir=xdg;
    if (!dir.is_absolute()) {
        if (auto home=std::getenv("HOME")) dir=fs::path(home)/".config";
    }
#endif
    if (!dir.is_absolute()) {
        TraceLog(LOG_WARNING,"No user config directory, using %s",old.c_str());
        return old;
    }
    dir/="BirdRacer";
    std::error_code ec;
    fs::create_directories(dir,ec);
    if (ec) {
        TraceLog(LOG_WARNING,"Cannot create config directory: %s",ec.message().c_str());
        return old;
    }
    auto name=(dir/"settings.cfg").string();
    if (!fs::exists(name,ec) && !ec && fs::exists(old,ec)) {
        std::ifstream from(old,std::ios::binary);
        std::ofstream to(name+".tmp",std::ios::binary);
        to << from.rdbuf();
        if (!replace(to,name)) return old;
    }
    if (ec) TraceLog(LOG_WARNING,"Cannot check settings: %s",ec.message().c_str());
    return name;
}
}

Game::Game(const char* configFile) {
    path = configFile ? configFile : settingsPath();
    std::ifstream file(path);
    std::string key;
    bool newKeys=false;
    double value;
    std::string line;
    while (std::getline(file,line)) {
        std::istringstream row(line);
        if (!(row >> key >> value) || !std::isfinite(value)) continue;
        if (key == "fps") fps = value >= 45 ? 60 : 30;
        if (key == "msaa") scene.aa = value >= 2;
        if (key == "fullscreen") fullscreen = value >= .5f;
        if (key == "reflections") scene.reflections = value >= .5f;
        if (key == "bloom") scene.bloom = value >= .5f;
        int n = int(std::clamp(value,0.,512.));
        if (key=="bird") picks[0]=ui.selected=std::min(n,9);
        if (key=="track") ui.course=std::min(n,9);
        if (key=="difficulty") ui.difficulty=std::min(n,2);
        if (key=="countdown") ui.countdown=value>=.5;
        if (key=="fov") scene.baseFov=float(std::clamp(value,45.,90.));
        if (key=="quality") scene.high=value>=.5;
        if (key=="finishReplay") finishReplay=value>=.5;
        if (key=="raceStats") raceStats=value>=.5;
        if (key=="reduce") scene.reduced=value>=.5;
        for (int i=0;i<22;++i)
            if (key=="key"+std::to_string(i) && i%11!=7) {
                if (!newKeys && ((i==6 && n==KEY_T) || (i==17 && n==KEY_I))) continue;
                keys.bind(i,n);
            }
        if (key=="controls") newKeys=true;
        for (int i=0;i<Track::Count;++i)
            if (key=="best27_"+std::to_string(i) && value>0 && value<86400) ui.best[i]=value;
        for (int i=0;i<Track::Count;++i)
            if (key=="best"+std::to_string(i) && value>0 && value<86400) oldBest[i]=value;
        value = std::clamp(value, 0., 1.);
        if (key == "master") ui.volume[0] = value;
        if (key == "music") ui.music = value;
        if (key == "sfx") ui.volume[1] = value;
        if (key == "brightness") brightness = value;
    }
    audio.setLevels(ui.volume[0], ui.volume[1]);
    setRate(fps);
    canvas = loadSurface(1280,720);
    if (canvas.id) SetTextureFilter(canvas.texture,TEXTURE_FILTER_BILINEAR);
    else fullscreen = false;
    scene.target = canvas;
    scene.scenic = true;
    demo.current.distance = 45;
    demo.current.height = 4;
    ui.dress(scene);
    scene.reset(sky, demo);
}

void Game::setRate(int rate) {
    fps = rate >= 45 ? 60 : 30;
    SetTargetFPS(fps);
}

void Game::toggleScreen() {
    if (canvas.id) fullscreen = !fullscreen;
}

Game::~Game() {
    save();
    if (canvas.id) UnloadRenderTexture(canvas);
}

void Game::save() {
    if (path.empty()) return;
    std::ofstream file(path+".tmp");
    file << "master " << ui.volume[0] << "\nmusic " << ui.music
         << "\nsfx " << ui.volume[1] << "\nbrightness " << brightness
         << "\nfullscreen " << fullscreen << "\nfps " << fps
         << "\nmsaa " << (scene.aa ? 4 : 0) << "\nreflections " << scene.reflections
         << "\nbloom " << scene.bloom << '\n';
    file << "bird " << picks[0] << "\ntrack " << ui.course << "\ndifficulty " << ui.difficulty
         << "\ncountdown " << ui.countdown << "\nfov " << scene.baseFov << "\nreduce " << scene.reduced << '\n';
    file << "quality " << scene.high << "\nfinishReplay " << finishReplay
         << "\nraceStats " << raceStats << '\n';
    file << "controls 2\n";
    for (int i=0;i<22;++i) if (i%11!=7) file << "key" << i << ' ' << keys.code[i] << '\n';
    file << std::setprecision(17);
    for (int i=0;i<Track::Count;++i) file << "best27_" << i << ' ' << ui.best[i] << '\n';
    for (int i=0;i<Track::Count;++i)
        if (oldBest[i]>0) file << "best" << i << ' ' << oldBest[i] << '\n';
    replace(file,path);
}

void Game::go(Screen screen) {
    next = screen;
    if (screen != Screen::RESULTS && state != Screen::CHARACTER_SELECT) audio.play(Cue::Click);
}

void Game::enter() {
    Screen old = state;
    if (old == Screen::SETTINGS || old == Screen::PAUSED) save();
    if (old==Screen::RESULTS && (next==Screen::CHARACTER_SELECT || next==Screen::TRACK_SELECT))
        players.clear();
    state = next;
    ui.reset();
    slider = -1;
    cursor = 0;
    switch (state) {
    case Screen::HOME:
        audio.stopRace();
        players.clear();
        ui.selected = picks[0];
        ui.dress(scene);
        scene.reset(sky, demo);
        break;
    case Screen::MODE_SELECT:
        ui.selected=picks[0];
        ui.dress(scene);
        scene.reset(sky,demo);
        cursor = mode;
        break;
    case Screen::CHARACTER_SELECT:
        ui.selected = picks[choosing];
        break;
    case Screen::TRACK_SELECT:
        ui.selected = picks[0];
        break;
    case Screen::RACING:
        if (old==Screen::RESULTS && ui.cup) ui.course=(firstTrack+round)%Track::Count;
        start();
        break;
    case Screen::RESULTS:
        result = 0;
        ui.notice("FINISH");
        audio.play(Cue::Finish);
        break;
    case Screen::CREDITS:
        scroll = 0;
        break;
    default: break;
    }
}

void Game::back() {
    if (state == Screen::TRACK_SELECT) {
        choosing = count - 1;
        go(Screen::CHARACTER_SELECT);
    } else if (state == Screen::CHARACTER_SELECT) {
        if (choosing == 0) go(Screen::MODE_SELECT);
        else { ui.selected = picks[--choosing]; ui.pad.reset(); }
    } else if (state != Screen::HOME) go(Screen::HOME);
}

void Game::start() {
    audio.stopRace();
    count = std::clamp(count, 1, config::maxPlayers);
    scene.releaseReflection();
    track = Track(ui.course,mode==5,ui.difficulty);
    players.clear();
    panelError = false;
    int pads[4]{-1,-1,-1,-1}, connected=0;
    for (int i=0;i<4;++i) if (IsGamepadAvailable(i)) pads[connected++]=i;
    for (int i = 0; i < count; ++i) {
        Player& p = players.emplace_back(audio, i, picks[i]);
        p.pad = count<=2 ? pads[i] : i<2 ? -1 : pads[i-2];
        p.waitEnter = IsKeyDown(KEY_ENTER);
        p.waitA = p.pad>=0 && IsGamepadAvailable(p.pad) &&
                  IsGamepadButtonDown(p.pad,GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        p.keys = keys;
        p.view.baseFov = scene.baseFov;
        p.view.reduced = scene.reduced;
        p.view.high=scene.high;
        p.view.aa = scene.aa;
        p.view.reflections = scene.reflections;
        p.view.bloom = scene.bloom;
        p.view.multiplayer = count>1;
        p.view.target = canvas;
        p.current.side = (i - (count - 1) * .5f) * 2.6f;
        p.view.reset(track, p);
        if (count > 1) {
            p.panel = loadSurface(count == 2 ? 640 : 1280, 720);
            if (!p.panel.id) {
                players.clear();
                state = next = Screen::MODE_SELECT;
                cursor = mode;
                panelError = true;
                return;
            }
            SetTextureFilter(p.panel.texture, TEXTURE_FILTER_BILINEAR);
            p.view.target = p.panel;
        }
    }
    field = AI(mode == 1 || mode == 5 ? 0 : bots);
    showKeys = firstRace;
    firstRace = false;
    ui.record = -1;
    ui.cup = mode==6;
    ui.finalRound = round==9;
    if (ui.cup && !round) firstTrack=ui.course;
    if (mode==5) loadReplay();
    elapsed = accumulator = 0;
    statsUntil = raceStats ? 3. : 0.;
    countdown = ui.countdown ? int(std::lround(3 / config::timing.step)) : 0;
    intro=scene.reduced ? 120 : 240;
    replayTick=0;
}

void Game::beginCountdown() {
    if (countdown) audio.play(Cue::Countdown);
    else {
        scene.releaseReflection();
        for (auto& p : players) p.hud.notice("GO!");
    }
}

void Game::checkPads() {
    missingPad = 0;
    bool used[4]{};
    for (auto& p : players) {
        if (p.pad>=0 && IsGamepadAvailable(p.pad)) used[p.pad]=true;
        else p.pad=-1;
    }
    for (int i=0;i<count;++i) {
        auto& p=players[i];
        if (p.pad>=0 || p.finish || (count>2 && i<2)) continue;
        for (int j=0;j<4;++j) {
            if (used[j] || !IsGamepadAvailable(j)) continue;
            used[j]=true;
            p.pad=j;
            p.waitA=IsGamepadButtonDown(j,GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            break;
        }
        if (p.pad<0 && p.scheme==Scheme::Pad) {
            missingPad=i+1;
            return;
        }
    }
}

bool Game::statsVisible() const {
    return state==Screen::RACING && state==next && !intro && !countdown &&
           !replayTick && elapsed<statsUntil;
}

void Game::controls() {
    if (state==Screen::RACING && !intro && !countdown && !replayTick && IsKeyPressed(KEY_F3))
        statsUntil = statsVisible() ? 0. : elapsed+3.;
    if (state==Screen::RACING && replayTick) {
        if (menuEnter() || ui.pad.accept) go(Screen::RESULTS);
        return;
    }
    if (state==Screen::RACING || state==Screen::PAUSED) checkPads();
    if (state == Screen::RACING) {
        if (!IsKeyDown(KEY_ENTER))
            for (auto& p : players) p.waitEnter = false;
        for (auto& p : players)
            if (p.waitA && (p.pad<0 ||
                !IsGamepadButtonDown(p.pad,GAMEPAD_BUTTON_RIGHT_FACE_DOWN))) p.waitA = false;
        if (missingPad || !IsWindowFocused() || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P) || ui.pad.start) {
            state = next = Screen::PAUSED;
            ui.reset();
            audio.pause(true);
            audio.play(Cue::Click);
            for (auto& p : players) p.input = {};
        } else if (!intro && !countdown && fade <= 0) {
            for (auto& p : players) {
                if (p.finish) continue;
                p.readKeys(count == 1);
            }
        }
        return;
    }
    if (state==Screen::RESULTS && round==10) {
        if (ui.pad.accept || ui.pad.back || menuEnter() || IsKeyPressed(KEY_ESCAPE) ||
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) go(Screen::HOME);
        return;
    }
    if (state == Screen::RESULTS && (IsKeyPressed(KEY_TAB) || ui.pad.next)) result = (result + 1) % count;
    if (state == Screen::CHARACTER_SELECT || state == Screen::TRACK_SELECT ||
        state == Screen::PAUSED || state == Screen::RESULTS) {
        if ((state == Screen::CHARACTER_SELECT || state == Screen::TRACK_SELECT) &&
            (IsKeyPressed(KEY_ESCAPE) || ui.pad.back)) return back();
        switch (ui.controls(state)) {
        case Action::ChangeBird:
            choosing=0;
            go(Screen::CHARACTER_SELECT);
            break;
        case Action::ChangeTrack:
            go(Screen::TRACK_SELECT);
            break;
        case Action::Start:
            if (state==Screen::RESULTS && ui.cup) {
                if (++round==10) {
                    ui.reset();
                    return;
                }
            }
            if (state == Screen::CHARACTER_SELECT) {
                picks[choosing] = ui.selected;
                if (choosing + 1 == count) go(Screen::TRACK_SELECT);
                else { ui.selected = picks[++choosing]; ui.pad.reset(); }
            } else go(Screen::RACING);
            break;
        case Action::Resume:
            if (missingPad || !IsWindowFocused()) break;
            save();
            audio.pause(false);
            ui.pad.reset();
            for (auto& p : players) {
                p.waitEnter = IsKeyDown(KEY_ENTER);
                p.waitA = p.pad>=0 && IsGamepadAvailable(p.pad) &&
                          IsGamepadButtonDown(p.pad,GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            }
            state = next = Screen::RACING;
            break;
        case Action::Menu: go(Screen::HOME); break;
        case Action::Back: back(); break;
        default: break;
        }
    }
}

Field Game::rivals(int index) const {
    static const char* names[]{"P1","P2","P3","P4"};
    Field others(field);
    for (int i = 0; i < count; ++i) {
        if (i == index) continue;
        const Player& p = players[i];
        others.racers[others.count++]={&p,names[i],p.view.scarf,p.finish,1};
    }
    return others;
}

void Game::fly(Player& p) {
    auto& bird = p;
    auto& input = p.input;
    auto& hud = p.hud;
    constexpr double dt = config::timing.step;
    constexpr float seconds = float(dt);
    bool boosting = bird.boosting;
    bool drafting = input.drafting;
    float impact = bird.impact;
    auto stored = bird.stored;
    unsigned previousEvent = bird.eventId;
    float cooldown = bird.cooldown;

    bool recovering = bird.recovery > 0;
    Score score = bird.score;
    input.drafting = p.drafting;
    bird.update(track, input, seconds);
    input.roll = 0;
    p.peak = std::max(p.peak, bird.speed);
    if (bird.boosting && !boosting) {
        hud.notice("BOOST", true);
        audio.play(Cue::Boost);
    }
    bool drift = input.brake && std::abs(input.yaw) > .15f;
    if (drift && !p.drifting) audio.play(Cue::Drift);
    p.drifting = drift;
    if (bird.impact > impact) audio.play(Cue::Collision);
    if (input.drafting && !drafting) hud.notice("SLIPSTREAM", true);
    if (bird.score.centers > score.centers) audio.play(Cue::Center);
    if (bird.score.clips > score.clips) audio.play(Cue::Clip);
    if (bird.cooldown > cooldown) audio.play(Cue::Roll);
    if (recovering && bird.recovery == 0) audio.play(Cue::Shield,.78f);
    else if (bird.stored != stored)
        {
        audio.play(Cue::Shield,.7f+.12f*int(bird.stored));
    }
    if (bird.eventId != previousEvent) {
        if (std::string_view(bird.event) == "Checkpoint!") audio.play(Cue::Launch);
        hud.notice(bird.event);
        constexpr const char* help[]{"","SHIELD: blocks one hit","BOOST: burst of speed","DIRT: drop it behind you",
            "TELEPORT: swap with the racer ahead","MAGNET: pulls you to rings","PULSE: slows nearby rivals"};
        if (bird.stored != stored && bird.stored != Powerup::None) hud.notice(help[int(bird.stored)]);
        p.view.burst(track, bird);
    }
    p.view.update(track, bird, seconds);
    if (bird.current.distance >= track.length()) {
        p.finish = elapsed + bird.finishFraction * dt;
        hud.notice("FINISH");
    }
}

void Game::items() {
    Bird* racers[config::maxPlayers + config::maxBots]{};
    int size = 0;
    for (auto& p : players) racers[size++] = &p;
    for (auto& r : field.racers) racers[size++] = &r.bird;
    auto notice = [&](int i, const char* text) {
        if (i < count) players[i].hud.notice(text);
    };
    auto blocked = [&](int i) {
        if (!racers[i]->block()) return false;
        notice(i,"BLOCKED");
        return true;
    };

    for (auto& dirt : track.dirt) {
        dirt.life -= float(config::timing.step);
        for (int i = 0; i < size && dirt.life > 0; ++i) {
            auto& b = *racers[i];
            auto& pos = b.current;
            if (pos.distance >= track.length() || std::abs(pos.distance-dirt.distance) > 1.6f) continue;
            if (std::hypot(pos.side-dirt.side,pos.height-dirt.height) > 3.f) continue;
            dirt.life = 0;
            if (!blocked(i)) {
                b.slow = std::max(b.slow,dirt.slow * (b.species == Species::Raven ? 1.5f : 1.f));
                b.takeHit();
                notice(i,"DIRT!");
                if (i < count) audio.play(Cue::Collision);
            }
        }
    }
    std::erase_if(track.dirt, [](const Dirt& d) { return d.life <= 0; });

    for (int i = 0; i < size; ++i) {
        Bird& b = *racers[i];
        auto& pos = b.current;
        if (pos.distance >= track.length() || b.stored == Powerup::None) continue;
        if (i < count) {
            if (!players[i].input.use) continue;
            players[i].input.use = false;
        } else if (b.itemAge < .55f) continue;

        Powerup item = b.stored;
        switch (item) {
        case Powerup::Shield:
            if (b.shield) { notice(i,"Shield already up"); continue; }
            b.shield = true;
            break;
        case Powerup::Boost:
            b.burst = std::max(b.burst,b.itemTime(2.4f));
            break;
        case Powerup::Dirt:
            track.dirt.push_back({pos.distance-6,pos.side,pos.height,b.itemTime(10),b.itemTime(2)});
            break;
        case Powerup::Magnet:
            b.pullTime = b.itemTime(5);
            break;
        case Powerup::Pulse:
            for (int j = 0; j < size; ++j) {
                auto& rival = *racers[j];
                if (i == j || rival.current.distance >= track.length()) continue;
                if (std::abs(rival.current.distance-pos.distance) > 24 || blocked(j)) continue;
                rival.slow = std::max(rival.slow,b.itemTime(1.35f));
                rival.takeHit();
                notice(j,"PULSE HIT");
            }
            break;
        case Powerup::Teleport: {
            int ahead = -1;
            float nearest = track.length();
            for (int j = 0; j < size; ++j) {
                float d = racers[j]->current.distance;
                if (d > pos.distance && d < nearest) {
                    ahead = j;
                    nearest = d;
                }
            }
            if (ahead < 0 || b.swapDelay > 0 || racers[ahead]->swapDelay > 0) {
                notice(i,ahead < 0 ? "NO TARGET" : "WAIT");
                continue;
            }
            if (blocked(ahead)) notice(i,"Swap blocked");
            else {
                b.swapPlace(*racers[ahead]);
                for (int j : {i,ahead})
                    if (j < count) players[j].view.reset(track,players[j]);
                notice(ahead,"You got teleported!");
                const char* name=ahead<count ? TextFormat("P%d",ahead+1) : field.racers[ahead-count].name;
                notice(i,TextFormat("Swapped with %s",name));
            }
            break;
        }
        case Powerup::None: continue;
        }
        b.stored = Powerup::None;
        if (item!=Powerup::Teleport) notice(i,itemName(item));
        if (i < count) audio.play(item == Powerup::Boost ? Cue::Boost : Cue::Shield, .7f+.12f*int(item));
    }
}

void Game::step() {
    constexpr double dt = config::timing.step;
    if (intro) {
        if (!--intro) beginCountdown();
        return;
    }
    if (replayTick) {
        if (replayTick>=count*420) go(Screen::RESULTS);
        else ++replayTick;
        return;
    }
    for (auto& p : players) p.hud.tick(float(dt));
    if (countdown) {
        for (auto& p : players) p.view.update(track,p,float(dt));
        --countdown;
        if (countdown % int(std::lround(1/dt)) == 0)
            audio.play(Cue::Countdown, countdown ? 1.f : 1.5f);
        if (!countdown) beginCountdown();
        return;
    }
    items();
    float lead = 0;
    for (auto& p : players) lead = std::max(lead, p.current.distance);
    // Check everyone's draft before anyone moves.
    for (int i = 0; i < count; ++i) {
        auto& p = players[i];
        if (!p.finish) p.drafting = rivals(i).leader(p) >= 0;
    }
    field.update(track, lead, ui.difficulty, elapsed);
    bool done = true;
    for (auto& p : players) {
        if (!p.finish) {
            fly(p);
            if (finishReplay && !scene.reduced) {
                p.ending.push_back(p.current);
                if (p.ending.size()>240) p.ending.pop_front();
            }
        }
        else {
            p.update(track,{},float(dt));
            p.view.update(track,p,float(dt));
        }
        if (!p.finish) done = false;
    }
    if (mode==5) updateReplay();
    elapsed += dt;
    if (done) {
        finishRace();
        forecast = field;
        forecastTime = elapsed;
        audio.stopRace();
        if (finishReplay && !scene.reduced && std::all_of(players.begin(),players.end(),
            [](const Player& p){return p.ending.size()>1;})) replayTick=1;
        else go(Screen::RESULTS);
    }
}
void Game::estimate() {
    for (int i = 0; i < 64; ++i) {
        if (std::all_of(forecast.racers.begin(), forecast.racers.end(),
                        [](const Rival& r) { return r.finish > 0; })) break;
        forecast.update(track, track.length(), ui.difficulty, forecastTime);
        forecastTime += config::timing.step;
    }
}

void Game::cinematic() {
    int index=replayTick ? (replayTick-1)/420 : 0;
    auto& player=players[index];
    player.hud.dress(scene);
    Pose pose=player.current;
    Camera3D camera{{},{},{0,1,0},53,CAMERA_PERSPECTIVE};
    float time=0;
    int digit=(countdown+119)/120;
    float progress=digit-countdown/120.f;
    if (replayTick) {
        int tick=(replayTick-1)%420;
        auto& frames=player.ending;
        float frame=std::min(1.f,tick/390.f)*(frames.size()-1);
        int i=int(frame);
        auto a=frames[i], b=frames[std::min(i+1,int(frames.size())-1)];
        float t=frame-i;
        pose={std::lerp(a.distance,b.distance,t),std::lerp(a.side,b.side,t),
              std::lerp(a.height,b.height,t),std::lerp(a.pitch,b.pitch,t),
              std::lerp(a.yaw,b.yaw,t),std::lerp(a.bank,b.bank,t),std::lerp(a.spin,b.spin,t)};
        time=frame/120;
        auto s=track.sample(pose.distance);
        auto bird=s.offset(pose.side,pose.height);
        auto line=track.sample(track.length());
        if (tick<150) {
            camera.position=Vector3Add(s.offset(pose.side-7,pose.height+3),Vector3Scale(s.tangent,-5));
        } else if (tick<290) {
            camera.position=Vector3Add(s.offset(pose.side+5,pose.height+5),Vector3Scale(s.tangent,7));
        } else {
            camera.position=Vector3Add(line.offset(frames.back().side-8,frames.back().height+2),
                                       Vector3Scale(line.tangent,4));
            camera.fovy=42;
        }
        camera.target=bird;
    } else if (intro) {
        time=scene.reduced ? 0 : 2-intro/120.f;
        pose.distance=55+time*6;
        auto s=track.sample(pose.distance);
        camera.position=Vector3Add(s.offset(pose.side+5-time,pose.height+1.3f),
                                   Vector3Scale(s.tangent,2-time*2));
        camera.target=s.offset(pose.side,pose.height);
        camera.fovy=40;
    } else {
        time=3-countdown/120.f;
        auto ring=nextFeature(track,0,Kind::Ring);
        if (digit==3) {
            camera.position=track.sample(7+23*progress).offset(8-9*progress,track.night()?5:14);
            camera.target=track.sample(58+30*progress).position;
        } else if (digit==2 && ring) {
            camera.position=track.sample(ring->distance-18+10*progress).offset(ring->side+5-5*progress,3);
            camera.target=track.sample(ring->distance).offset(ring->side,ring->height);
        } else {
            auto s=track.sample(0);
            camera.position=Vector3Add(s.offset(pose.side,5-3*progress),Vector3Scale(s.tangent,-14+7*progress));
            camera.target=s.offset(pose.side,0);
        }
    }
    scene.shot(track,pose,camera,time);
    auto title=[](const char* text,int y,int size,Color color) {
        int x=640-MeasureText(text,size)/2;
        DrawText(text,x+3,y+3,size,BLACK);
        DrawText(text,x,y,size,color);
    };
    if (intro || replayTick) {
        DrawRectangleGradientV(0,460,1280,260,Fade(BLACK,0),Fade(BLACK,.92f));
        title(replayTick ? "Finish!" : "Your race is starting",512,50,WHITE);
        title(TextFormat("%s   /   P%d   %s",track.name(),index+1,birds[picks[index]].name),
              580,30,{94,255,205,255});
        if (replayTick) title("Enter / A   Skip replay",651,20,LIGHTGRAY);
        else if (!scene.reduced) DrawRectangle(0,0,1280,720,Fade(BLACK,std::max(0.f,1-intro/22.f)));
    } else {
        DrawRectangle(0,0,1280,720,Fade(BLACK,std::max(0.f,1-time*5)));
        int size=int(106+38*std::exp(-progress*6));
        int y=digit==1 ? 150 : 330;
        DrawCircle(640,y,89,Fade(BLACK,.55f));
        title(TextFormat("%d",digit),y-size/2,size,WHITE);
    }
}

void Game::drawRace(int steps, double dt) {
    ClearBackground({9,17,34,255});
    if (state==Screen::RACING && (intro || replayTick || (countdown && !scene.reduced)))
        return cinematic();
    bool results = state == Screen::RESULTS;
    if (results && round==10) return standings();
    float alpha = float(accumulator / config::timing.step);
    for (int i = 0; i < count; ++i) {
        if (results && i != result) continue;
        Player& p = players[i];
        Field others = rivals(i);
        RaceView race{track, p, others, forecast, p.finish ? p.finish : elapsed,
                      p.peak, p.view.particleCount(), count > 1 ? i+1 : 0, p.finish};
        if (results && count == 2) {
            for (int j = 0; j < 2; ++j)
                DrawTextureRec(players[j].panel.texture, {0,0,640,-720}, {640.f*j,0}, WHITE);
            ui.results(race);
            return;
        }
        p.view.draw(track, p, alpha, &others);
        if (!results) {
            p.hud.hud(race, float(countdown * config::timing.step));
            if (count>1 && state==Screen::RACING && showKeys && elapsed<5 && !countdown) hints(i);
            if (p.finish) DrawText("FINISHED", count == 2 ? 216 : 530, 170, 38, WHITE);
        }
        if (statsVisible()) ui.debug(race, dt, steps);
        if (p.panel.id) {
            EndTextureMode();
            if (canvas.id) BeginTextureMode(canvas);
            if (count == 2) {
                DrawTextureRec(p.panel.texture, {0,0,640,-720}, {640.f*i,0}, WHITE);
            } else {
                Rectangle dest{float(i%2)*640, float(i/2)*360, 640, 360};
                if (results) dest = {0,0,1280,720};
                DrawTexturePro(p.panel.texture, {0,0,1280,-720}, dest, {}, 0, WHITE);
                if (!results) DrawRectangleLinesEx(dest, 2, BLACK);
            }
        }
        if (results) ui.results(race);
    }
    if (count == 2) DrawRectangle(638,0,4,720,{9,17,34,255});
    if (!results && count == 3) {
        DrawText(track.name(), 700, 440, 38, WHITE);
        for (int i = 0; i < count; ++i)
            DrawText(TextFormat("P%d     %.0f m left", i+1,
                     std::max(0.f, track.length()-players[i].current.distance)),
                     700, 520+45*i, 23, WHITE);
    }
    if (count==1 && state==Screen::RACING && showKeys && elapsed<5 && !countdown) hints(0);
    if (state==Screen::RACING && ui.cup) DrawText(TextFormat("ROUND %d / 10",round+1),560,95,20,YELLOW);
    if (state == Screen::PAUSED) {
        ui.pause();
        if (missingPad) {
            DrawRectangle(375,22,530,47,Fade(BLACK,.85f));
            DrawText(TextFormat("Reconnect a gamepad for P%d",missingPad),432,34,24,YELLOW);
        }
    }
}

void Game::frame(double dt) {
    float audioDt = float(std::clamp(dt, 0.0, 1.0));
    dt = std::clamp(dt, 0.0, config::timing.maxFrameTime);
    ui.pad.read(float(dt));
    bool shortcut = altDown() && IsKeyPressed(KEY_ENTER);
    if (shortcut) for (auto& p : players) p.waitEnter = true;
    if (shortcut || IsKeyPressed(KEY_F11)) toggleScreen();
    if (fullscreen != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) {
        ToggleBorderlessWindowed();
        fullscreen = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    }
    if (state == next) controls();
    if (state==Screen::RACING && next==state && IsWindowFocused()) {
        if (!IsCursorHidden()) HideCursor();
    } else if (IsCursorHidden()) ShowCursor();
    int steps = 0;
    const auto& timing = config::timing;
    if (state == Screen::RACING && state == next && fade <= 0) {
        accumulator += dt;
        while (accumulator >= timing.step && steps < timing.maxSteps && state == next) {
            step();
            accumulator -= timing.step;
            ++steps;
        }
        if (accumulator >= timing.step) accumulator = std::fmod(accumulator, timing.step);
        if (state == next && !intro && !countdown && !replayTick) {
            for (int i = 0; i < count; ++i) {
                const auto& p = players[i];
                audio.engine(i, p.finish ? 0.f : p.speed, count);
            }
        }
    }
    if (state == Screen::RESULTS) {
        estimate();
        ui.tick(float(dt));
    }
    bool racing = (state == Screen::RACING || state == Screen::PAUSED) && !intro && !countdown;
    audio.music(ui.music, racing, audioDt);
    BeginDrawing();
    if (canvas.id) BeginTextureMode(canvas);
    if (state == Screen::RACING || state == Screen::RESULTS || state == Screen::PAUSED)
        drawRace(steps, dt);
    else menu(float(dt));
    float light = brightness - .5f;
    DrawRectangle(0,0,1280,720,light < 0 ? Fade(BLACK,-light*1.5f) : Fade(WHITE,light*.65f));
    fade = std::clamp(fade + float(dt)*(next == state ? -5.f : 6.f), 0.f, 1.f);
    DrawRectangle(0,0,1280,720,Fade(BLACK,fade*fade*(3-2*fade)));
    if (canvas.id) {
        EndTextureMode();
        ClearBackground(BLACK);
        auto box = screenBox(GetScreenWidth(),GetScreenHeight());
        DrawTexturePro(canvas.texture,{0,0,1280,-720},box,{},0,WHITE);
    }
    EndDrawing();
    if (fade == 1 && next != state) enter();
}

void Game::loadReplay() {
    ticks=0;
    run.clear();
    replay.clear();
    if (!players.empty()) players.front().view.ghost=nullptr;
    trial=0;
    if (path.empty()) return;
    auto name=path+".ghost27-"+std::to_string(ui.difficulty)+"-"+std::to_string(ui.course);
    std::ifstream file(name,std::ios::binary);
    if (!file) {
        std::error_code ec;
        if (fs::exists(name,ec) || ec) TraceLog(LOG_WARNING,"Cannot open %s",name.c_str());
        return;
    }
    std::uint32_t tag=0, format=0, frames=0;
    double step=0, time=0;
    if (!file.read((char*)&tag,sizeof tag) || tag!=magic) return;
    file.read((char*)&format,sizeof format);
    file.read((char*)&step,sizeof step);
    if (format!=version || step!=config::timing.step) return;
    file.read((char*)&frames,sizeof frames);
    file.read((char*)&time,sizeof time);
    if (!file || !frames || frames>432000 || !(time>0 && time<3600) ||
        std::abs(time/step-frames+.5)>.500001) {
        TraceLog(LOG_WARNING,"Invalid ghost duration in %s",name.c_str());
        return;
    }
    auto start=file.tellg();
    file.seekg(0,std::ios::end);
    if (!file || file.tellg()-start!=std::streamoff(frames*sizeof(Pose))) {
        TraceLog(LOG_WARNING,"Invalid ghost size in %s",name.c_str());
        return;
    }
    file.seekg(start);
    replay.resize(frames);
    file.read((char*)replay.data(),frames*sizeof(Pose));
    bool valid=file && file.peek()==EOF && replay.back().distance>=track.length();
    float previous=0;
    // Time trials have no swaps, and even a boosted bird moves less than a metre per tick.
    for (const Pose& p : replay) {
        if (!valid) break;
        valid=previous<track.length() && p.distance>previous && p.distance-previous<=1 &&
              std::abs(p.side)<=Track::width && std::abs(p.height)<=Track::ceiling &&
              std::isfinite(p.pitch) && std::abs(p.pitch)<=config::physics.maxPitch &&
              std::isfinite(p.yaw) && std::abs(p.yaw)<=65 &&
              std::isfinite(p.bank) && std::abs(p.bank)<=90 &&
              std::isfinite(p.spin) && std::abs(p.spin)<=360*(1+time/config::physics.rollCooldown);
        previous=p.distance;
    }
    if (!valid) {
        TraceLog(LOG_WARNING,"Invalid ghost frames in %s",name.c_str());
        replay.clear();
        return;
    }
    trial=time;
}

void Game::updateReplay() {
    auto& p=players.front();
    run.push_back(p.current);
    p.view.ghost=nullptr;
    if (ticks<int(replay.size())) {
        ghost=replay[ticks];
        p.view.ghost=&ghost;
    }
    ++ticks;
}

void Game::finishRace() {
    auto& best=ui.best[ui.course];
    for (int i=0;i<count;++i) {
        if (!best || players[i].finish<best) {
            best=players[i].finish;
            ui.record=i;
        }
    }
    save();
    double time=players.front().finish;
    if (mode==5 && !path.empty() && (!trial || time<trial)) {
        auto name=path+".ghost27-"+std::to_string(ui.difficulty)+"-"+std::to_string(ui.course);
        std::ofstream file(name+".tmp",std::ios::binary);
        auto frames=std::uint32_t(run.size());
        file.write((const char*)&magic,sizeof magic);
        file.write((const char*)&version,sizeof version);
        file.write((const char*)&config::timing.step,sizeof config::timing.step);
        file.write((char*)&frames,sizeof frames);
        file.write((char*)&time,sizeof time);
        file.write((char*)run.data(),run.size()*sizeof(Pose));
        replace(file,name);
    }
    if (!ui.cup) return;
    AI remaining=field;
    double now=elapsed;
    for (int i=0;i<36000;++i) {
        if (std::all_of(remaining.racers.begin(),remaining.racers.end(),
            [](const Rival& r){return r.finish>0;})) break;
        remaining.update(track,track.length(),ui.difficulty,now);
        now+=config::timing.step;
    }
    field=remaining;
    std::vector<double> times{time};
    for (auto& r : field.racers) times.push_back(r.finish ? r.finish : 1e9);
    int order[8]{};
    std::iota(order,order+bots+1,0);
    std::stable_sort(order,order+bots+1,[&](int a,int b){return times[a]<times[b];});
    constexpr int award[]{10,8,6,5,4,3,2,1};
    for (int i=0;i<=bots;++i) points[order[i]]+=award[i];
}

void Game::standings() {
    int order[8]{};
    std::iota(order,order+bots+1,0);
    std::stable_sort(order,order+bots+1,[&](int a,int b){return points[a]>points[b];});
    DrawText("CHAMPIONSHIP   /   FINAL STANDINGS",230,64,40,LIME);
    for (int i=0;i<=bots;++i) {
        int id=order[i], y=154+54*i;
        Color color=id ? WHITE : LIME;
        DrawText(TextFormat("%d    %s",i+1,id ? field.racers[id-1].name : "YOU"),360,y,29,color);
        DrawText(TextFormat("%d pts",points[id]),785,y,29,color);
    }
    DrawText("Enter / A    Return home",470,635,23,WHITE);
}
