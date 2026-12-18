// Bird Racer by Syed Musab | MIT License
#include "Game.hpp"
#include "Roster.hpp"
#include <cstdio>
#include <string_view>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>

void testRoutes() {
    constexpr float lengths[]={5145.11f,5772.70f,5234.35f,5534.51f,6159.09f,
                               5507.09f,5578.54f,5650.53f,5417.94f,5612.00f};
    for (int i=0;i<Track::Count;++i) {
        int rings=1000,items=1000;
        for (int level=0;level<3;++level) {
            Track track(i,false,level);
            assert(std::abs(track.length()-lengths[i])<.1f);
            assert(track.sample(track.length()*.45f).tangent.z>.25f);
            for (float d=0;d<track.length();d+=.5f) {
                auto t=track.sample(d).tangent;
                assert(std::hypot(t.x,t.z)>.7f);
            }
            Track copy(i,false,level);
            int nr=0,ni=0;
            float low=0,high=0;
            float last=-100;
            int groups=0;
            Bird chain,miss;
            Bird bird;
            for (const auto& f:track.features()) {
                if (f.kind!=Kind::Gate && f.kind!=Kind::Obstacle &&
                    f.kind!=Kind::Pickup && f.kind!=Kind::Ring) continue;
                assert(f.distance-last>=34+12*level || (f.cluster && f.distance-last==8) || (f.kind==Kind::Obstacle && f.distance==last));
                last=f.distance;
                if (f.kind==Kind::Pickup) {
                    auto same=nextFeature(copy,f.distance-.1f,Kind::Pickup);
                    assert(same && same->item==f.item && same->side==f.side);
                    ++ni;
                }
                if (f.kind==Kind::Ring) {
                    low=std::min(low,f.side);
                    high=std::max(high,f.side);
                }
                if (f.cluster) {
                    for (auto b:{&chain,&miss}) {
                        b->current.distance=f.distance-.01f;
                        b->current.side=f.side+(b==&miss && f.cluster<0 ? 6 : 0);
                        b->current.height=f.height;
                        b->update(track,{},float(config::timing.step));
                    }
                    if (f.cluster>0) {
                        ++groups;
                        assert(std::string_view(chain.event)=="Ultimate Boost!" && chain.burst>2);
                        assert(miss.burst==0);
                    }
                }
                if (f.kind!=Kind::Ring || ++nr>3) continue;
                bird.current.distance=f.distance-.01f;
                bird.current.side=f.side;
                bird.current.height=f.height;
                bird.update(track,{},float(config::timing.step));
                if (nr==2) assert(std::string_view(bird.event)=="2x Boost");
                if (nr==3) assert(std::string_view(bird.event)=="3x Boost");
            }
            assert(low<=-19 && high>=19 && track.mapRings.size()==size_t(nr));
            assert(groups>=4 && nr<rings && ni<items && ni>0);
            rings=nr;
            items=ni;
        }
    }
}

void testBirds() {
    static_assert(birdCount==10);
    const float dt=float(config::timing.step);
    Track track;
    Bird owl(UI::stats(0)), falcon(UI::stats(1)), eagle(UI::stats(2));
    Bird king(UI::stats(3)), sparrow(UI::stats(4)), hummingbird(UI::stats(5));
    Bird raven(UI::stats(6)), phoenix(UI::stats(7)), albatross(UI::stats(8)), pelican(UI::stats(9));
    assert(albatross.speed>falcon.speed && falcon.speed>sparrow.speed);
    BirdInput input;
    input.yaw=1;
    sparrow.update(track,input,dt);
    albatross.update(track,input,dt);
    assert(sparrow.current.yaw>albatross.current.yaw);
    input.brake=true;
    raven.update(track,input,dt);
    owl.update(track,input,dt);
    assert(raven.charge>owl.charge);
    input={};
    input.pace=1.22f;
    float a=hummingbird.speed,b=eagle.speed;
    hummingbird.update(track,input,dt);
    eagle.update(track,input,dt);
    assert(hummingbird.speed-a>eagle.speed-b);
    input.boost=true;
    eagle.energy=pelican.energy=falcon.energy=1;
    for (auto bird : {&eagle,&pelican,&falcon}) bird->update(track,input,dt);
    assert(pelican.energy>eagle.energy && eagle.energy>falcon.energy);
    Bird fresh(UI::stats(9)), plain;
    fresh.update(track,{},dt);
    plain.update(track,{},dt);
    assert(fresh.energy<plain.energy);
    for (auto bird : {&owl,&hummingbird,&phoenix}) {
        bird->current.side=Track::width+1;
        bird->update(track,{},dt);
    }
    assert(owl.speed>hummingbird.speed && phoenix.burst>1);
    for (auto bird : {&king,&plain}) {
        auto ring=nextFeature(track,0,Kind::Ring);
        bird->current.distance=ring->distance-.01f;
        bird->current.side=ring->side;
        bird->current.height=ring->height;
        bird->update(track,{},dt);
        bird->update(track,{},dt);
    }
    assert(king.speed>plain.speed && king.itemTime(4)==3);
    for (int map=0;map<Track::Count;++map) {
        Track route(map);
        for (auto& profile : birds) {
            Bird pilot(profile.stats);
            for (int i=0; i<40000 && pilot.current.distance<route.length(); ++i) {
                BirdInput keys;
                keys.pace=1.22f;
                keys.boost=i%360<120;
                pilot.update(route,keys,dt);
                assert(std::isfinite(pilot.speed) && pilot.speed>0);
            }
            assert(pilot.current.distance>=route.length());
            auto s=pilot.score;
            assert(s.centers+s.clips+s.misses==route.ringCount);
        }
    }
    std::puts("All ten birds completed all ten tracks");
}

int main(int argc,char** argv) {
    testRoutes();
    testBirds();
    if (argc==2 && std::string_view(argv[1])=="--logic") return 0;
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_MSAA_4X_HINT);
    InitWindow(1280,720,"Bird Racer - test");
    if(!IsWindowReady()) return 2;
    {
        Game game("");
        game.frame(0.016);
        game.frame(0.016);
        std::puts("Menu OK");
    }
    {
        Audio audio;
        audio.setLevels(0,0);
        Player first(audio,0,0);
        Player second(audio,1,1);
        Track test;
        auto pickup = nextFeature(test, 0, Kind::Pickup);
        assert(pickup);
        first.current.distance = pickup->distance - .01f;
        first.current.side = pickup->side;
        first.current.height = pickup->height;
        first.update(test, first.input, float(config::timing.step));
        assert(first.stored == pickup->item);
        Bird full;
        full.stored=Powerup::Boost;
        full.current.distance=pickup->distance-.01f;
        full.current.side=pickup->side;
        full.current.height=pickup->height;
        full.update(test,{},float(config::timing.step));
        assert(full.stored==Powerup::Boost && std::string_view(full.event)=="Item slot full");
        assert(second.stored == Powerup::None && second.current.distance == 0);
        assert(first.scheme != second.scheme && first.ratings.speed != second.ratings.speed);
        first.stored = Powerup::None;
        first.current.distance = pickup->distance - .01f;
        first.update(test, {}, float(config::timing.step));
        assert(first.stored == Powerup::None);

        second.shield = true;
        second.current.distance = pickup->distance - .01f;
        second.current.side = pickup->side;
        second.current.height = pickup->height;
        second.update(test, {}, float(config::timing.step));
        assert(second.stored == (pickup->item==Powerup::Shield ? Powerup::None : pickup->item));
        assert(second.block() && !second.block());

        Bird guarded;
        guarded.shield = true;
        guarded.current.side = Track::width + 1;
        BirdInput boost;
        boost.boost = true;
        guarded.update(test, boost, float(config::timing.step));
        assert(guarded.shield);
        guarded.current.side = Track::width + 1;
        guarded.update(test, {}, float(config::timing.step));
        assert(!guarded.shield);

        Bird gatePilot;
        auto gate = nextFeature(test, 0, Kind::Gate);
        assert(gate);
        gatePilot.current.side=gate->side;
        gatePilot.current.distance = gate->distance - .01f;
        gatePilot.update(test, {}, float(config::timing.step));
        assert(gatePilot.fast());
        auto eventId = gatePilot.eventId;
        gatePilot.current.side=gate->side;
        gatePilot.current.distance = gate->distance - .01f;
        gatePilot.update(test, {}, float(config::timing.step));
        assert(gatePilot.eventId == eventId);

        Bird pilot;
        auto ring = nextFeature(test, 0, Kind::Ring);
        for (int pass = 0; pass < 2; ++pass) {
            pilot.current.distance = ring->distance - .01f;
            pilot.current.side=ring->side;
            pilot.current.height=ring->height;
            pilot.update(test, {}, float(config::timing.step));
            assert(pilot.score.centers == 1);
        }
        assert(config::timing.maxSteps * config::timing.step >= config::timing.maxFrameTime);
        UI ui(audio);
        Renderer renderer;
        AI empty(0), waiting(3);
        BeginDrawing();
        ui.results({test,pilot,empty,empty,1,1,0});
        ui.results({test,pilot,waiting,empty,1,1,0});
        EndDrawing();
        for (int map=0; map<Track::Count; ++map) {
            Track track(map), copy(map);
            const Feature* last=nullptr;
            int obstacles=0;
            for (auto& f : track.features()) {
                if (f.kind==Kind::Obstacle) {
                    ++obstacles;
                    Bird probe;
                    probe.current.distance=f.distance-.01f;
                    probe.current.side=f.side;
                    probe.update(track,{},float(config::timing.step));
                    assert(probe.impact>0);
                }
                if (f.kind!=Kind::Ring) continue;
                auto same=nextFeature(copy,f.distance-.1f,Kind::Ring);
                assert(same && same->side==f.side && same->height==f.height);
                if (last) {
                    float gap=f.distance-last->distance;
                    assert(gap==108 || gap==104 || gap==100 || gap==8);
                    assert(std::hypot(f.side-last->side,f.height-last->height)<5);
                }
                last=&f;
            }
            assert(obstacles>0);
            std::printf("Track %d rings %d\n",map,track.ringCount);
            Bird b;
            AI ai;
            renderer.reset(track,b);
            double elapsed = 0, finish = 0;
            const double dt = config::timing.step;
            for(int i=0; i<40000; i++) {
                ai.update(track,b.current.distance,1,elapsed);
                for (auto& rival : ai.racers) assert(rival.bird.impact==0);
                if (!finish) {
                    BirdInput input;
                    input.boost = i%440 < 100;
                    input.roll = (i==1500) - (i==1800);
                    input.drafting = ai.leader(b)>=0;
                    b.update(track,input,static_cast<float>(dt));
                    renderer.update(track,b,static_cast<float>(dt));
                    if(b.current.distance >= track.length()) finish=elapsed+b.finishFraction*dt;
                    if(i%500==0 || finish) {
                        BeginDrawing();
                        Field field(ai);
                        renderer.draw(track,b,.5f,&field);
                        RaceView race{track,b,ai,ai,elapsed,b.speed,renderer.particleCount()};
                        if(finish) ui.results(race);
                        else ui.hud(race,0);
                        EndDrawing();
                    }
                }
                elapsed+=dt;
                if(finish && std::all_of(ai.racers.begin(),ai.racers.end(),[](const Rival& v){return v.finish>0;})) break;
            }
            assert(finish>0 && std::isfinite(finish));
            for(auto& v:ai.racers) assert(v.finish>0 && std::isfinite(v.finish));
            int total=b.score.centers+b.score.clips+b.score.misses;
            assert(total==track.ringCount);
            std::printf("%s: %.2fs, %d rings evaluated, player and all five rivals finished\n",track.name(),finish,total);
        }
    }
    CloseWindow();
}
