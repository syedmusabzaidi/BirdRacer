// Bird Racer by Syed Musab | MIT License
#include "Game.hpp"
#include "Roster.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>

namespace {
int first = 0, last = 6;

void checkBird(const Bird& b, int rings) {
    auto& p=b.current;
    assert(std::isfinite(p.distance+p.side+p.height+p.yaw+p.pitch+p.spin+p.bank+b.speed));
    assert(b.energy>=0 && b.energy<=1);
    assert(b.score.centers+b.score.clips+b.score.misses==rings);
}
}

void testModes() {
    Game game("");
    SetTargetFPS(0);
    game.bots=7;
    auto draw=[&]() {
        BeginDrawing();
        BeginTextureMode(game.canvas);
        game.drawRace(1,config::timing.step);
        EndTextureMode();
        ClearBackground(BLACK);
        DrawTextureRec(game.canvas.texture,{0,0,1280,-720},{},WHITE);
        EndDrawing();
        if (game.state!=Screen::RACING) return;
        Image frame=LoadImageFromTexture(game.canvas.texture);
        assert(frame.data);
        ImageFlipVertical(&frame);
        int w=game.count>1 ? 640 : 1280;
        int h=game.count>2 ? 360 : 720;
        for (int i=0;i<game.count;++i) {
            int lit=0;
            for (int x=32;x<w;x+=32) for (int y=32;y<h;y+=32) {
                auto c=GetImageColor(frame,x+w*(i%2),y+h*(i/2));
                if (c.r+c.g+c.b>100) ++lit;
            }
            assert(lit>10);
        }
        UnloadImage(frame);
    };

    for (int mode=first;mode<=last;++mode) {
        game.mode=mode;
        game.count=mode==0 || mode>=5 ? 1 : std::max(mode,2);
        for (int bird=0;bird<birdCount;++bird) {
            game.next=Screen::HOME;
            game.enter();
            game.round=0;
            std::fill_n(game.points,8,0);
            for (int i=0;i<game.count;++i) game.picks[i]=(bird+i)%birdCount;
            game.ui.difficulty=bird%3;
            game.scene.aa=bird%2==0;
            game.scene.bloom=bird%4<2;
            game.scene.reflections=bird%3!=1;
            game.scene.reduced=bird%2!=0;
            for (int map=0;map<Track::Count;++map) {
                if (mode!=6 || !map) game.ui.course=map;
                game.ui.countdown=(bird+map)%2==0;
                game.next=Screen::RACING;
                game.enter();
                assert(game.state==Screen::RACING && game.track.id()==map);
                assert(game.canvas.id && int(game.players.size())==game.count);
                assert(game.field.bots==((mode==1 || mode==5) ? 0 : 7));
                while (game.intro || game.countdown) game.step();
                assert(game.elapsed==0);
                for (int j=0;j<40000 && game.next==Screen::RACING;++j) {
                    for (int i=0;i<game.count;++i) {
                        auto& p=game.players[i];
                        if (p.finish) continue;
                        p.input.pace=1.22f;
                        p.input.use=p.stored!=Powerup::None;
                        p.input.boost=(j+i*73)%520<120;
                        if (j==1600) p.input.roll=i%2 ? -1 : 1;
                    }
                    game.step();
                    if (j==600+bird*300) draw();
                }
                assert(game.next==Screen::RESULTS);
                game.enter();
                for (int j=0;j<600;++j) {
                    game.estimate();
                    if (std::all_of(game.forecast.racers.begin(),game.forecast.racers.end(),
                        [](const Rival& r){return r.finish>0;})) break;
                }
                for (auto& r : game.forecast.racers) {
                    assert(r.finish>0 && std::isfinite(r.finish));
                    checkBird(r.bird,game.track.ringCount);
                }
                for (auto& p : game.players) {
                    assert(p.finish>0 && std::isfinite(p.finish));
                    checkBird(p,game.track.ringCount);
                }
                if (bird==map) draw();
                if (mode==6) {
                    assert(std::accumulate(game.points,game.points+8,0)==39*(map+1));
                    game.ui.pad.accept=true;
                    game.controls();
                    assert(game.round==map+1);
                    if (game.round==10) draw();
                }
                std::printf("PASS mode=%d track=%d bird=%d players=%d\n",mode,map,bird,game.count);
                std::fflush(stdout);
            }
        }
    }
}

int main(int argc,char** argv) {
    if (argc==2) first=last=std::atoi(argv[1]);
    if (first<0 || last>6) return 1;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280,720,"Bird Racer matrix");
    if (!IsWindowReady()) return 2;
    testModes();
    CloseWindow();
}
