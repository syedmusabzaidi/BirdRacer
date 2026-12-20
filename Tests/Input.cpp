// Bird Racer by Syed Musab | MIT License
#include "Game.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstdio>
#include <fstream>
#include <map>
#include <limits>

namespace {
bool held[512]{}, pressed[512]{}, pads[4]{}, buttons[4][32]{};
float stick[4][6]{};
}

extern "C" bool __wrap_IsKeyDown(int key) { return held[key]; }
extern "C" bool __wrap_IsKeyPressed(int key) { return pressed[key]; }
extern "C" bool __wrap_IsGamepadAvailable(int pad) {
    assert(pad>=0 && pad<4);
    return pads[pad];
}
extern "C" bool __wrap_IsGamepadButtonDown(int pad,int button) { return buttons[pad][button]; }
extern "C" bool __wrap_IsGamepadButtonPressed(int pad,int button) { return buttons[pad][button]; }
extern "C" float __wrap_GetGamepadAxisMovement(int pad,int axis) { return stick[pad][axis]; }

void testModes() {
    const char* file="bird-modes-test.cfg";
    std::remove("bird-modes-test.cfg.ghost27-2-3");
    std::ofstream(file) << "bird 4\ntrack 3\ncountdown 0\ndifficulty 2\nfov 121\nreduce 1\n";
    {
        Game game(file);
        assert(game.ui.course==3 && game.picks[0]==4 && !game.ui.countdown);
        assert(game.ui.difficulty==2 && game.scene.reduced && game.scene.baseFov==90);
        assert(!game.raceStats && !game.statsVisible());
        pads[0]=pads[2]=false;
        pads[1]=pads[3]=true;
        game.count=4;
        game.mode=4;
        game.next=Screen::RACING;
        game.enter();
        game.players[2].waitA=true;
        pads[1]=false;
        game.controls();
        assert(game.state==Screen::PAUSED && game.missingPad==3);
        assert(!game.players[2].waitA);
        pads[2]=true;
        game.checkPads();
        assert(!game.missingPad && game.players[2].pad==2 && game.players[3].pad==3);
        pads[1]=true;
        pads[2]=false;
        game.count=2;
        game.mode=1;
        game.next=Screen::RACING;
        game.enter();
        assert(game.players[0].pad==1 && game.players[1].pad==3);
        auto& first=game.players[0];
        assert(game.intro>0);
        while (game.intro) game.step();
        game.countdown=1;
        auto start=first.current.distance;
        game.step();
        assert(first.current.distance==start && game.elapsed==0);
        first.current.distance=game.track.length();
        first.finish=12;
        auto view=game.rivals(1);
        assert(view.count==1 && view.racers[0].bird==&first);
        assert(view.place(game.players[1],13)==2 && view.place(game.players[1],11)==1);
        assert(view.leader(game.players[1])==-1);
        auto speed=first.peak;
        game.step();
        assert(first.current.distance>game.track.length() && first.finish==12 && first.peak==speed);
        game.count=1;
        game.mode=5;
        game.enter();
        assert(!game.showKeys);
        assert(game.field.bots==0);
        for (auto& f : game.track.features()) {
            if (f.kind==Kind::Pickup)
                assert(f.item==Powerup::Shield || f.item==Powerup::Boost || f.item==Powerup::Magnet);
        }
        for (int i=0;i<60000 && game.next==Screen::RACING;++i) game.step();
        assert(game.next==Screen::RESULTS && game.ui.record==0);
        game.keys.bind(0,KEY_Z);
        game.keys.bind(1,KEY_UP);
    }
    {
        Game game(file);
        assert(game.keys.code[0]==KEY_Z && game.keys.code[11]==KEY_S);
        game.mode=5;
        game.next=Screen::RACING;
        game.enter();
        while (game.intro) game.step();
        game.step();
        assert(game.trial==game.ui.best[3] && game.trial>0);
        assert(game.players.front().view.ghost && game.replay.size()>100);
        const char* ghost="bird-modes-test.cfg.ghost27-2-3";
        Pose last=game.replay.back();
        auto writePose=[&](Pose p) {
            std::fstream f(ghost,std::ios::binary|std::ios::in|std::ios::out);
            f.seekp(-std::streamoff(sizeof(Pose)),std::ios::end);
            f.write((const char*)&p,sizeof p);
        };
        for (auto angle : {&Pose::pitch,&Pose::yaw,&Pose::bank,&Pose::spin}) {
            for (float bad : {1e20f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}) {
                Pose p=last;
                p.*angle=bad;
                writePose(p);
                game.loadReplay();
                assert(!game.trial && game.replay.empty());
            }
        }
        writePose(last);
        game.loadReplay();
        assert(game.trial>0);
        float finish=game.replay.back().distance;
        auto setFinish=[&](float distance) {
            std::fstream f(ghost,std::ios::binary|std::ios::in|std::ios::out);
            f.seekp(-std::streamoff(sizeof(Pose)),std::ios::end);
            f.write((const char*)&distance,sizeof distance);
        };
        setFinish(game.track.length()+5);
        game.loadReplay();
        assert(!game.trial && game.replay.empty());
        setFinish(0);
        game.loadReplay();
        assert(!game.trial && game.replay.empty() && !game.players.front().view.ghost);
        setFinish(finish);
        game.loadReplay();
        assert(game.trial>0);
        for (int offset : {8,4,0}) {
            std::fstream f(ghost,std::ios::binary|std::ios::in|std::ios::out);
            if (offset!=8) {
                f.seekp(8);
                f.write((const char*)&config::timing.step,sizeof config::timing.step);
            }
            f.seekp(offset);
            f.put(char(123));
            f.close();
            game.loadReplay();
            assert(game.trial==0 && game.replay.empty());
        }
        std::ofstream old(ghost,std::ios::binary);
        double oldTime=34;
        old.write((char*)&oldTime,sizeof oldTime);
        old.close();
        game.loadReplay();
        assert(!game.trial && game.replay.empty());
        game.mode=6;
        game.bots=7;
        for (int i=0;i<10;++i) {
            game.enter();
            assert(game.ui.course==(3+i)%10 && !game.showKeys);
            bool teleport=false;
            for (auto& f : game.track.features()) if (f.item==Powerup::Teleport) teleport=true;
            assert(teleport);
            for (int j=0;j<60000 && game.next==Screen::RACING;++j) game.step();
            assert(game.next==Screen::RESULTS);
            game.enter();
            int total=0;
            for (int score : game.points) total+=score;
            assert(total==39*(i+1));
            pressed[KEY_ENTER]=true;
            game.controls();
            pressed[KEY_ENTER]=false;
            assert(game.ui.course==game.track.id());
        }
        assert(game.round==10 && game.state==Screen::RESULTS);
        game.frame(.03);
        game.mode=1;
        game.count=2;
        game.scene.reduced=false;
        game.ui.countdown=true;
        for (int pass=0;pass<3;++pass) {
            game.finishReplay=pass!=2;
            game.next=Screen::RACING;
            game.enter();
            assert(game.intro && game.countdown);
            while (game.intro || game.countdown) game.step();
            assert(game.elapsed==0);
            for (auto& p:game.players) p.current.distance=game.track.length()-120;
            for (int j=0;j<2000 && !game.replayTick && game.next==Screen::RACING;++j) game.step();
            if (pass<2) {
                assert(game.replayTick==1);
                auto time=game.elapsed;
                for (int j=0;j<425;++j) game.step();
                assert(game.elapsed==time && game.players[1].ending.size()==240);
                game.ui.pad.accept=pass==1;
                pressed[KEY_ENTER]=pass==0;
                game.controls();
                pressed[KEY_ENTER]=false;
            } else assert(game.players[0].ending.empty());
            assert(game.next==Screen::RESULTS);
            game.enter();
        }
    }
    std::ofstream(file) << "raceStats 1\nreduce 1\n";
    {
        Game game(file);
        assert(game.raceStats);
        for (int mode=0;mode<7;++mode) {
            game.mode=mode;
            game.count=mode==0 || mode>=5 ? 1 : std::max(2,mode);
            game.ui.countdown=mode%2==0;
            game.next=Screen::RACING;
            game.enter();
            assert(!game.statsVisible());
            while (game.intro || game.countdown) game.step();
            assert(game.elapsed==0 && game.statsVisible());
            for (int i=0;i<350;++i) game.step();
            assert(game.statsVisible());
            for (int i=0;i<12;++i) game.step();
            assert(!game.statsVisible());
            if (mode==0) {
                pressed[KEY_F3]=true;
                game.controls();
                pressed[KEY_F3]=false;
                assert(game.statsUntil==game.elapsed+3.);
                game.state=game.next=Screen::RACING;
                assert(game.statsVisible());
                pressed[KEY_F3]=true;
                game.controls();
                pressed[KEY_F3]=false;
                assert(game.statsUntil==0.);
            }
        }
        game.raceStats=false;
        game.next=Screen::RACING;
        game.enter();
        while (game.intro || game.countdown) game.step();
        assert(!game.statsVisible());
    }
    {
        Game game(file);
        assert(!game.raceStats);
    }
    std::remove(file);
    std::remove("bird-modes-test.cfg.ghost27-2-3");
}

int main() {
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280,720,"Bird Racer input test");
    if (!IsWindowReady()) return 2;
    {
        Audio audio;
        Player first(audio,0,0), second(audio,1,1);
        first.pad=0;
        second.pad=1;
        auto read=[&]() {
            first.readKeys(false);
            second.readKeys(false);
        };
        first.stored=Powerup::Boost;
        bool assist=first.assist;
        pressed[KEY_RIGHT_SHIFT]=pressed[KEY_COMMA]=pressed[KEY_SLASH]=true;
        first.readKeys(true);
        assert(first.input.use && first.input.roll==-1 && first.assist!=assist);
        pressed[KEY_RIGHT_SHIFT]=pressed[KEY_COMMA]=pressed[KEY_SLASH]=false;
        pressed[KEY_PERIOD]=true;
        first.readKeys(true);
        assert(first.input.roll==1);
        pressed[KEY_PERIOD]=false;
        first.input={};
        held[KEY_ENTER]=true;
        held[KEY_UP]=true;
        first.readKeys(true);
        assert(first.input.pitch==1 && first.input.pace>1);
        held[KEY_UP]=false;
        first.input={};
        second.waitEnter=true;
        read();
        assert(!first.input.boost && !second.input.boost);
        held[KEY_ENTER]=false;
        read();
        held[KEY_ENTER]=held[KEY_W]=held[KEY_A]=held[KEY_RIGHT]=true;
        held[KEY_DOWN]=true;
        pressed[KEY_LEFT_SHIFT]=pressed[KEY_Q]=pressed[KEY_PERIOD]=true;
        first.stored=Powerup::Shield;
        second.stored=Powerup::Magnet;
        read();
        assert(first.input.roll==-1 && second.input.roll==1);
        assert(first.input.use && !second.input.use);
        assert(!first.input.boost && second.input.boost);
        assert(first.input.yaw==-1 && second.input.yaw==1);
        assert(first.input.pitch==1 && second.input.pitch==-1);
        assert(first.input.pace>1 && second.input.pace>1);

        first.input=second.input={};
        for (bool& key : held) key=false;
        for (bool& key : pressed) key=false;
        held[KEY_SPACE]=held[KEY_RIGHT_CONTROL]=pressed[KEY_RIGHT_SHIFT]=true;
        read();
        assert(first.input.boost && !second.input.boost);
        assert(!first.input.brake && second.input.brake);
        assert(!first.input.use && second.input.use);

        first.input=second.input={};
        held[KEY_SPACE]=held[KEY_RIGHT_CONTROL]=pressed[KEY_RIGHT_SHIFT]=false;
        pads[0]=pads[1]=true;
        stick[0][GAMEPAD_AXIS_LEFT_X]=.8f;
        stick[1][GAMEPAD_AXIS_LEFT_X]=-.8f;
        buttons[0][GAMEPAD_BUTTON_RIGHT_TRIGGER_2]=true;
        buttons[0][GAMEPAD_BUTTON_RIGHT_FACE_DOWN]=true;
        buttons[1][GAMEPAD_BUTTON_LEFT_TRIGGER_2]=true;
        buttons[1][GAMEPAD_BUTTON_RIGHT_FACE_LEFT]=true;
        read();
        assert(first.input.yaw>.7f && second.input.yaw<-.7f);
        assert(first.input.boost && second.input.brake);
        assert(!first.input.use && second.input.use);
        pads[1]=false;
        read();
        assert(second.input.yaw==0 && !second.input.brake);
        pads[0]=false;
        MenuInput pad;
        for (int i=0; i<4; ++i) {
            pads[i]=true;
            stick[i][0]=.2f;
            buttons[i][GAMEPAD_BUTTON_RIGHT_FACE_DOWN]=true;
            pad.read(.02f);
            assert(pad.accept && !pad.x);
            pad.reset();
            pad.read(.02f);
            assert(!pad.accept);
            buttons[i][GAMEPAD_BUTTON_RIGHT_FACE_DOWN]=false;
            stick[i][0]=-.85f;
            pad.read(.02f);
            assert(pad.x==-1);
            pad.read(.1f);
            assert(!pad.x);
            pad.read(.3f);
            assert(pad.x==-1);
            pad.reset();
            pad.read(.6f);
            assert(!pad.x);
            stick[i][0]=0;
            pads[i]=false;
            pad.read(.02f);
        }
        auto wide=screenBox(2560,1080);
        auto tall=screenBox(1280,1024);
        assert(wide.x==320 && wide.width==1920 && tall.y==152);

        auto center=menuMouse({1280,540},2560,1080);
        assert(center.x==640 && center.y==360);
        assert(menuMouse({100,0},1280,1024).y<0);
        assert(menuMouse({100,400},2560,1080).x<0);
        UI ui(audio);
        pads[3]=true;
        auto press=[&](int button) {
            buttons[3][button]=true;
            ui.pad.read(.02f);
            auto action=ui.controls(Screen::PAUSED);
            buttons[3][button]=false;
            ui.pad.read(.02f);
            return action;
        };
        for (int i=0;i<4;++i) press(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
        press(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
        assert(std::abs(ui.music-.40f)<.001f);
        assert(press(GAMEPAD_BUTTON_MIDDLE_RIGHT)==Action::Resume);
        assert(press(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT)==Action::Resume);
    }
    {
        const char* file="bird-input-test.cfg";
        std::ofstream(file) << "music 0.42\nmaster 9\nsfx -1\nbad ignored\nbrightness 0.7\n";
        Game game(file);
        auto tap=[&](int button) {
            buttons[3][button]=true;
            game.frame(.1);
            buttons[3][button]=false;
            for(int i=0;i<5;++i) game.frame(.1);
        };
        game.frame(.04);
        assert(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
        held[KEY_LEFT_ALT]=pressed[KEY_ENTER]=true;
        game.frame(.04);
        held[KEY_LEFT_ALT]=pressed[KEY_ENTER]=false;
        assert(!IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
        tap(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
        tap(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        auto moveDown=[&]() {
            buttons[3][GAMEPAD_BUTTON_LEFT_FACE_DOWN]=true;
            game.frame(.04);
            buttons[3][GAMEPAD_BUTTON_LEFT_FACE_DOWN]=false;
            game.frame(.04);
        };
        for (int i=0;i<5;++i) moveDown();
        tap(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
        for (int i=0;i<3;++i) {
            moveDown();
            tap(GAMEPAD_BUTTON_LEFT_FACE_LEFT);
        }
        for (int i=0;i<6;++i) moveDown();
        tap(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
        tap(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
        std::ifstream input(file);
        std::map<std::string,float> saved;
        std::string key;
        float value;
        while (input>>key>>value) saved[key]=value;
        assert(saved.size()==49 && saved.at("fps")==60 && saved.at("msaa")==0);
        assert(saved.at("master")==1 && saved.at("sfx")==0);
        assert(saved.at("music")==.42f && saved.at("brightness")==.7f);
        assert(saved.at("reflections")==0 && saved.at("bloom")==0);
        assert(saved.at("fullscreen")==0);
        assert(saved.at("quality")==1 && saved.at("finishReplay")==1);
        assert(saved.at("raceStats")==1);
        pressed[KEY_ESCAPE]=true;
        game.frame(.04);
        pressed[KEY_ESCAPE]=false;
        assert(!game.quit);
        tap(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
        assert(game.quit);
    }
    std::remove("bird-input-test.cfg");
    testModes();
    CloseWindow();
    std::puts("Input passed");
}
