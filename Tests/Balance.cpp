// Bird Racer by Syed Musab | MIT License
#include "AI.hpp"
#include "Roster.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

int main() {
    constexpr double dt=config::timing.step;
    Track test;
    for (int level : {-1,3}) {
        AI a(7), b(7);
        for (int i=0;i<600;++i) {
            a.update(test,0,level,i*dt);
            b.update(test,0,std::clamp(level,0,2),i*dt);
            for (int j=0;j<7;++j)
                if (a.racers[j].bird.current.distance!=b.racers[j].bird.current.distance) return 5;
        }
    }
    for (int d=0;d<3;++d) {
        int wins[10]{}, hits=0;
        double margin[10]{};
        for (int map=0;map<Track::Count;++map) {
            Track track(map,false,d);
            for (int i=0;i<10;++i) {
                Bird b(birds[i].stats);
                AI ai(7);
                BirdInput input;
                input.pace=1.22f;
                double finish=0;
                for (int j=0;j<40000;++j) {
                    ai.update(track,b.current.distance,d,j*dt);
                    if (!finish) {
                        b.update(track,input,float(dt));
                        if (b.current.distance>=track.length()) finish=(j+b.finishFraction)*dt;
                    }
                    auto valid=[](const Bird& p) {
                        const auto& q=p.current;
                        return std::isfinite(q.distance+q.side+q.height+q.pitch+q.yaw+q.bank+q.spin+p.speed);
                    };
                    if (!valid(b)) return 1;
                    bool done=finish>0;
                    for (auto& r : ai.racers) {
                        if (!valid(r.bird)) return 2;
                        if (r.bird.impact>0) ++hits;
                        if (!(r.finish>0)) done=false;
                    }
                    if (done) break;
                    if (j==39999) return 3;
                }
                double best=ai.racers.front().finish;
                for (auto& r : ai.racers) best=std::min(best,r.finish);
                wins[i]+=finish<best;
                margin[i]+=best-finish;
            }
        }
        int total=0;
        double gap=0;
        for (int i=0;i<10;++i) {
            std::printf("%d %s %d %.2f\n",d,birds[i].name,wins[i],margin[i]/10);
            if (i<4) { total+=wins[i]; gap+=margin[i]; }
        }
        std::printf("level %d first four %d/40 %.2fs impacts %d\n",d,total,gap/40,hits);
        if (hits) return 4;
    }
}
