// Bird Racer by Syed Musab | MIT License
#include "UI.hpp"
#include "Roster.hpp"
#include "Renderer.hpp"
#include "Plumage.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>

namespace {
constexpr Color ink{8,15,35,255}, panel{19,34,65,255}, slate{40,61,101,255};
constexpr Color mint{70,239,211,255}, muted{199,218,246,255}, gold{255,209,89,255};

constexpr Rectangle startBox{778,526,452,68};
constexpr Rectangle choices[]{{778,277,452,66},{778,357,452,66},{778,437,452,66}};
constexpr Rectangle backBox{48,628,226,54};
constexpr Rectangle changeBox{778,139,452,112};
constexpr Rectangle resultBoxes[]{{110,550,250,62},{920,550,250,62},{380,550,250,62},{650,550,250,62}};
constexpr const char* levels[]{"EASY","MEDIUM","HARD"};
constexpr Color lime{70,239,211,255};
constexpr const char* places[]{"1ST PLACE","2ND PLACE","3RD PLACE","4TH PLACE",
                               "5TH PLACE","6TH PLACE","7TH PLACE","8TH PLACE","9TH PLACE","10TH PLACE","11TH PLACE"};

Rectangle mapButton(int i) { return {48+139.f*(i%5),458.f+(i<5 ? 73 : 0),130,63}; }
Rectangle card(int i) { return {48 + 139.f*(i%5), 458.f+73*(i/5), 130, 63}; }
Rectangle row(int i) { return {410, 175 + 68.0f*i, 460, 62}; }

void box(Rectangle r, Color c) {
    DrawRectangleRounded({r.x,r.y+3,r.width,r.height},.24f,8,Fade(BLACK,.3f));
    DrawRectangleRounded(r,.24f,8,c);
    DrawRectangle(int(r.x)+10,int(r.y)+7,3,int(r.height)-14,Fade(WHITE,.13f));
}

void center(const char* text, int x, int y, int size, Color c) {
    DrawText(text, x - MeasureText(text, size)/2, y, size, c);
}

void button(Rectangle r, const char* text, bool active) {
    box(r, active ? mint : slate);
    center(text, static_cast<int>(r.x+r.width/2), static_cast<int>(r.y+r.height/2)-11,
           22, active ? ink : WHITE);
}

const char* clockText(double seconds) {
    int ticks = static_cast<int>(std::lround(seconds * 100));
    return TextFormat("%02d:%02d.%02d", ticks/6000, ticks/100%60, ticks%100);
}

void italic(const char* label,int x,int y,int size,Color color,float anchor=0) {
    const float skew[]{.83f,0,0,0, -.21f,1,0,0, 0,0,1,0, x+size*.17f,float(y),0,1};
    rlPushMatrix();
    rlMultMatrixf(skew);

    int start=-int(MeasureText(label,size)*anchor);
    DrawText(label,start+2,3,size,Fade(ink,color.a/300.f));
    DrawText(label,start,0,size,color);
    if(size>=26) {
        DrawText(label,start+2,0,size,color);
        DrawText(label,start+1,-1,size,color);
    }
    rlPopMatrix();
}
}

void UI::dress(Renderer& renderer) const {
    const auto& b=birds[selected];
    renderer.body=b.body;
    renderer.wings=b.wings;
    renderer.scarf=b.scarf;
    renderer.span=b.span;
    renderer.species=b.stats.species;
    renderer.headSize=b.head;
    renderer.bill=b.beak;
}

UI::UI(Audio& sound) : audio(sound) {}

UI::~UI() {
    if (preview.id) UnloadRenderTexture(preview);
}

config::Ratings UI::stats(int index) {
    return birds[std::clamp(index,0,birdCount-1)].stats;
}

config::Ratings UI::ratings() const {
    return stats(selected);
}

void UI::reset() {
    pad.reset();
    cached = -1;
    hover = -1;
    focus = 0;
    drag = -1;
    for (auto& m : messages) m.clear();
}

Action UI::controls(Screen screen) {
    Vector2 pos = menuMouse();
    bool pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool moved = pos.x != mouse.x || pos.y != mouse.y;
    mouse = pos;
    auto over = [&](Rectangle rect) { return CheckCollisionPointRec(pos, rect); };
    bool enter = menuEnter() || pad.accept;
    int dx = horizontal();
    int dy = (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) -
             (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W));
    if (screen == Screen::TRACK_SELECT) {
        if (pad.y) focus = (focus + pad.y + 3) % 3;
        if (pad.x) {
            if (focus == 0) dx = pad.x;
            if (focus == 1) dy = -pad.x;
            if (focus == 2) countdown = pad.x > 0;
        }
    } else {
        if (pad.x) dx = pad.x;
        if (pad.y) dy = pad.y;
    }
    auto command = [&](Action a) {
        if (a == Action::Resume || screen == Screen::CHARACTER_SELECT) audio.play(Cue::Click);
        hover = -1;
        focus = 0;
        drag = -1;
        return a;
    };

    int target = -1;
    if (screen == Screen::TRACK_SELECT || screen == Screen::CHARACTER_SELECT) {
        if (screen == Screen::CHARACTER_SELECT) {
            for (int i=0; i<birdCount; ++i) if (over(card(i))) target = i;
        } else {
            for (int i=0; i<3; ++i) if (over(choices[i])) target = 10+i;
            for (int i=0; i<Track::Count; ++i) if (over(mapButton(i))) target = 15+i;
            if (over(changeBox)) target = 25;
        }
        if (over(startBox)) target = 26;
        if (over(backBox)) target = 27;
    } else if (screen == Screen::PAUSED) {
        for (int i=0; i<6; ++i) if (over(row(i))) target = 8+i;
    } else if (screen == Screen::RESULTS) {
        for (int i=0; i<(cup ? 2 : 4); ++i) if (over(resultBoxes[i])) target = 13+i;
    }
    if (moved && !pressed && drag < 0 && target >= 0 && target != hover)
        audio.play(Cue::Hover);
    hover = target;

    if (screen == Screen::TRACK_SELECT || screen == Screen::CHARACTER_SELECT) {
        if (enter || (pressed && over(startBox))) return command(Action::Start);
        if (pressed && over(backBox)) return command(Action::Back);
        if (screen==Screen::CHARACTER_SELECT) {
            selected=(selected+dx+5*dy+birdCount)%birdCount;
            if (pressed && target>=0 && target<birdCount) selected=target;
            if (dx || dy || (pressed && target>=0)) audio.play(Cue::Click);
            return Action::None;
        }
        if (dy) difficulty = (difficulty - dy + 3) % 3;
        bool tab = IsKeyPressed(KEY_TAB);
        bool toggle = IsKeyPressed(KEY_C);
        if (tab) dx = IsKeyDown(KEY_LEFT_SHIFT) ? -1 : 1;
        if (pressed && over(choices[0])) dx = pos.x<1035 ? -1 : 1;
        course=(course+dx+Track::Count)%Track::Count;
        for(int i=0;i<Track::Count;i++) {
            int key = i==9 ? KEY_ZERO : KEY_ONE+i;
            if(IsKeyPressed(key)) course=(i+5)%Track::Count;
        }
        if (pressed && target>=15 && target<15+Track::Count) course=target-15;
        if (toggle || (pressed && over(choices[2]))) countdown = !countdown;
        if (pressed && over(changeBox)) return command(Action::Back);
        if (pressed && over(choices[1])) difficulty = (difficulty + (pos.x<1035 ? 2 : 1)) % 3;
        if (dx || dy || tab || toggle || (pressed && target >= 0)) audio.play(Cue::Click);
    } else if (screen == Screen::PAUSED) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P) || pad.start || pad.back) return command(Action::Resume);
        if (pressed || !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) drag = -1;
        if (dy && drag < 0) {
            focus = (focus + dy + 6) % 6;
            audio.play(Cue::Hover);
        }
        for (int i = 0; i < 6; ++i) {
            if (drag < 0 && (moved || pressed) && over(row(i))) focus = i;
        }
        bool activate = pressed && over(row(focus));
        if (focus >= 2 && focus <= 4) {
            if (activate && pos.x>=598 && pos.x<=808) drag = focus;
            float& v = focus == 4 ? music : volume[focus-2];
            float before = v;
            if (drag >= 0) v = std::clamp((pos.x-608)/190, 0.0f, 1.0f);
            else v = std::clamp(v + dx*.05f, 0.0f, 1.0f);
            if (before != v) {
                audio.setLevels(volume[0],volume[1]);
                double now = GetTime();
                if (dx || pressed || now-lastTick >= .085) {
                    audio.play(Cue::Click);
                    lastTick = now;
                }
            }
        } else if (activate || enter) {
            if (focus == 0) return command(Action::Resume);
            if (focus == 1) return command(Action::Start);
            return command(Action::Menu);
        }
    } else if (screen == Screen::RESULTS) {
        if (IsKeyPressed(KEY_ESCAPE) || pad.back) return command(Action::Menu);
        if (IsKeyPressed(KEY_R)) return command(Action::Start);
        if (dx || dy) {
            int order[]{0,2,3,1};
            int i=0;
            while (i<4 && order[i]!=focus) ++i;
            focus = cup ? 1-focus : order[(i+4+(dx ? dx : dy))%4];
            audio.play(Cue::Hover);
        }
        for (int i = 0; i < (cup ? 2 : 4); ++i)
            if ((moved || pressed) && over(resultBoxes[i])) focus = i;
        if (enter || (pressed && over(resultBoxes[focus])))
            return command(focus==2 ? Action::ChangeBird : focus==3 ? Action::ChangeTrack :
                           focus ? Action::Menu : Action::Start);
    }
    return Action::None;
}

void UI::select(Renderer& renderer, int player, int total, bool trial) {
    const auto& b = birds[selected];
    if (!triedPreview) {
        triedPreview = true;
        preview = loadSurface(1280,720);
        if (preview.id) SetTextureFilter(preview.texture,TEXTURE_FILTER_BILINEAR);
    }
    if (preview.id && player) {
        cached = -1;
        float t = float(GetTime());
        BeginTextureMode(preview);
        ClearBackground(panel);
        DrawRectangleGradientV(0,0,1280,720,plumage::shade(b.wings,.52f),ink);
        DrawCircleGradient(650,350,540,Fade(b.body,.34f),Fade(b.wings,0));
        Camera3D camera{{3.4f,1.85f,5.7f},{0,0,0},{0,1,0},32,CAMERA_PERSPECTIVE};
        BeginMode3D(camera);
        plumage::Frame model{{0,.08f*std::sin(t*2),0},{1,0,0},{0,1,0},{0,0,1},t*3.2f,b.span};
        model.draw(b.body,b.wings,b.scarf,b.head,b.beak,b.stats.species);
        EndMode3D();
        EndTextureMode();
    } else if (preview.id && cached != (course+Track::Count*difficulty)*birdCount+selected) {
        Track route(course,trial,difficulty);
        rings = route.ringCount;
        Bird demo(ratings());
        demo.current.distance=50;
        dress(renderer);
        renderer.scenic=false;
        renderer.reset(route,demo);
        auto original=renderer.target;
        renderer.target=preview;
        renderer.draw(route,demo,1,nullptr);
        EndTextureMode();
        renderer.target=original;
        renderer.scenic=true;
        cached=(course+Track::Count*difficulty)*birdCount+selected;
    }
    if (renderer.target.id) BeginTextureMode(renderer.target);
    ClearBackground(ink);
    DrawRectangleGradientV(0,0,1280,720,panel,ink);
    DrawRectangle(48,96,1182,2,slate);
    DrawRectangle(48,96,player ? 340 : 680,3,mint);
    box({754,106,498,504},Fade(panel,.85f));
    italic(player ? "CHOOSE YOUR BIRD" : "CHOOSE YOUR TRACK",46,33,52,WHITE);
    if (player) DrawText(TextFormat("PLAYER %d  /  %d",player,total),1052,52,22,mint);
    else DrawText("RACE SETUP",1070,52,21,mint);
    if (preview.id) DrawTexturePro(preview.texture,{0,53,1280,-614},{48,112,686,329},{},0,WHITE);
    if (!preview.id) {
        box({48,112,686,329},panel);
        center("Preview unavailable",391,264,22,muted);
    }
    if (player) {
        for (int i=0; i<birdCount; ++i) {
            auto r=card(i);
            bool on=selected==i;
            box(r,on ? mint : hover==i ? slate : panel);
            int x=int(r.x), y=int(r.y);
            DrawRectangleRounded({r.x+13,r.y+13,45,7},1,6,birds[i].wings);
            DrawRectangleRounded({r.x+60,r.y+13,23,7},1,6,birds[i].body);
            const char* label=birds[i].name;
            if (i==0) label="Owl";
            if (i==1) label="Falcon";
            if (i==2) label="Eagle";
            DrawText(label,x+12,y+31,MeasureText(label,18)>108 ? 15 : 18,on ? ink : WHITE);
        }
        DrawText(b.name,778,117,42,WHITE);
        const char* labels[]{"Speed","Acceleration","Handling","Boost capacity","Drift skill","Weight"};
        auto r=b.stats;
        int bars[]{r.speed,r.acceleration,r.handling,r.capacity,r.drift,r.weight};
        for (int i=0; i<6; ++i) {
            int y=186+38*i;
            DrawText(labels[i],778,y,22,muted);
            for (int j=0; j<5; ++j)
                DrawRectangle(972+52*j,y+4,46,13,j<bars[i] ? mint : slate);
        }
        DrawText("PERK",778,435,18,mint);
        DrawText(b.perk,863,433,20,WHITE);
        DrawText("FLAW",778,473,18,gold);
        DrawText(b.flaw,863,471,20,WHITE);
        button(startBox,player==total ? "CHOOSE TRACK" : "NEXT PLAYER",true);
        DrawText("Arrow keys to browse     /     Enter to confirm",700,647,20,muted);
    } else {
        DrawRectangleGradientV(48,340,686,101,Fade(ink,0),Fade(ink,.96f));
        DrawText(best[course] ? TextFormat("BEST   %.3f s",best[course]) : "BEST   --",65,354,21,gold);
        italic(Track::names[course],65,387,38,WHITE);
        if (preview.id) italic(TextFormat("%d RINGS",rings),710,399,18,mint,1);
        for (int i=0; i<Track::Count; ++i) {
            auto rect=mapButton(i);
            bool on=course==i;
            box(rect,on ? mint : hover==15+i ? slate : panel);
            int x=int(rect.x), y=int(rect.y);
            DrawText(TextFormat("%d",(i+6)%10),x+11,y+8,16,on ? ink : mint);
            int size=20;
            while (MeasureText(Track::names[i],size)>114) --size;
            center(Track::names[i],x+65,y+34,size,on ? ink : WHITE);
        }
        box(changeBox,hover==25 ? slate : panel);
        DrawText("CHANGE BIRD",798,157,17,mint);
        DrawText(b.name,798,192,29,WHITE);
        const char* labels[]{"Track","Difficulty","Countdown"};
        const char* options[]{Track::names[course],levels[difficulty],countdown ? "ON" : "OFF"};
        for (int i=0;i<3;++i) {
            auto r=choices[i];
            int y=int(r.y);
            box(r,focus==i || hover==10+i ? slate : panel);
            DrawText(labels[i],796,y+22,19,focus==i ? mint : muted);
            center(options[i],1070,y+22,19,WHITE);
            DrawText("<",941,y+19,23,mint);
            DrawText(">",1197,y+19,23,mint);
        }
        button(startBox,"START RACE    [ENTER]",true);
        DrawText("Left / Right   Track      Up / Down   Difficulty      C   Countdown",488,647,19,muted);
    }
    button(backBox,"Back   [Esc]",hover==27);
}

void UI::notice(const char* text, bool status) {
    std::string label=text;
    if (label.find_first_of("abcdefghijklmnopqrstuvwxyz")==std::string::npos)
        for (size_t i=1;i<label.size();++i) label[i]=char(std::tolower(static_cast<unsigned char>(label[i])));
    auto& queue=messages[status];
    queue.push_back({label,1.5f});
}

void UI::tick(float dt) {
    for (auto& queue : messages) {
        if (queue.empty()) continue;
        queue.front().remaining-=dt;
        if (queue.front().remaining<=0) queue.pop_front();
    }
}

void UI::callouts(int x) const {
    for (int i = 0; i < 2; ++i) {
        if (messages[i].empty()) continue;
        const auto& m = messages[i].front();
        float age = 1.5f - m.remaining;
        float opacity = std::min({1.0f, age*12, m.remaining*4});
        float scale = 1 + .30f*std::exp(-age*9)*std::sin(age*23);
        int size = static_cast<int>((i ? 26 : 40) * scale);
        int y = 140 + 55*i - static_cast<int>(age*16);
        while (size>14 && MeasureText(m.text.c_str(),size)>(x==320 ? 304 : 720)) --size;
        for (int dx : {-2,2}) for (int dy : {-2,2})
            italic(m.text.c_str(),x+dx,y+12+dy,size,Fade(ink,opacity),.5f);
        italic(m.text.c_str(),x,y+12,size,Fade(i ? SKYBLUE : lime,opacity),.5f);
    }
}

static void drawCharge(const Bird& b, int x, int y) {
    if (b.pullTime > 0 || b.slow > 0)
        DrawText(b.slow > 0 ? "SLOWED" : "MAGNET",x,y-53,17,b.slow > 0 ? ORANGE : SKYBLUE);
    if (b.charge <= 0) return;
    Color color = b.charge < .35f ? SKYBLUE : (b.charge < .75f ? ORANGE : PINK);
    DrawText(TextFormat("DRIFT  %.0f%%",100*b.charge),x,y-24,17,color);
    DrawRectangle(x,y,174,6,ink);
    float end = x+174*b.charge;
    DrawRectangle(x,y,int(174*b.charge),6,color);
    for (int i = 0; i < 12; ++i) {
        float age = std::fmod(float(GetTime())*3+i*.37f,1.f);
        Vector2 start{end+age*(i-5)*5,y+3-age*(14+i%4*6)};
        DrawLineEx(start,{start.x-3,start.y+6},2,Fade(color,1-age));
    }
}

void drawItem(Powerup item,int x,int y) {
    Color c=itemColor(item);
    Vector2 p{float(x),float(y)};
    switch (item) {
    case Powerup::Shield:
        DrawRectangle(x-12,y-13,24,17,c);
        DrawTriangle({p.x-12,p.y+3},{p.x,p.y+16},{p.x+12,p.y+3},c);
        break;
    case Powerup::Boost:
    case Powerup::Teleport:
        for (int i : {-8,5}) {
            float a=p.x+i;
            DrawLineEx({a-5,p.y-11},{a+5,p.y},5,c);
            DrawLineEx({a+5,p.y},{a-5,p.y+11},5,c);
        }
        if (item==Powerup::Teleport) DrawEllipseLines(x,y,19,15,c);
        break;
    case Powerup::Dirt:
        DrawCircle(x-8,y+4,8,c);
        DrawCircle(x,y-4,11,c);
        DrawCircle(x+9,y+5,7,c);
        break;
    case Powerup::Magnet:
        DrawRing(p,7,14,0,180,24,c);
        for (int i : {-14,7}) DrawRectangle(x+i,y-12,7,13,c);
        break;
    case Powerup::Pulse:
        for (int i : {5,12,19}) DrawRing(p,i-3,i,0,360,32,c);
        break;
    default: break;
    }
}

static void powerSlot(const Bird& b,int x,int y) {
    Color c=b.stored==Powerup::None ? muted : itemColor(b.stored);
    Vector2 p{float(x),float(y)};
    float pulse=b.stored==Powerup::None ? 0.f : std::max(0.f,1-b.itemAge*1.6f);
    DrawCircle(x,y,34,Fade(ink,.95f));
    DrawRing(p,27,31+6*pulse,0,360,48,c);
    if (pulse>0) DrawRing(p,37+10*(1-pulse),40+10*(1-pulse),0,360,48,Fade(c,pulse));
    drawItem(b.stored,x,y);
    box({p.x-63,p.y+35,126,26},ink);
    center(itemName(b.stored),x,y+39,18,WHITE);
}

static void drawMap(const RaceView& race,bool split) {
    const auto& track=race.track;
    float w=split ? 144 : 204;
    float h=w*.77f;
    float x=(split ? 640 : 1280)-w-20;
    float y=99;
    box({x,y,w,h},Fade(ink,.83f));
    const auto& points=track.map;
    float left=track.mapMin.x,right=track.mapMax.x;
    float top=track.mapMin.y,bottom=track.mapMax.y;
    float route=w*.65f;
    float scale=std::min((route-20)/(right-left),(h-26)/(bottom-top));
    auto project=[&](Vector2 p) {
        return Vector2{x+route*.5f+(p.x-(left+right)*.5f)*scale,
                       y+h*.5f+(p.y-(top+bottom)*.5f)*scale};
    };
    for (int i=1;i<=120;++i)
        DrawLineEx(project(points[i-1]),project(points[i]),3,
                   track.length()*(i-1)/120<race.bird.current.distance ? mint : muted);
    for (auto r:track.mapRings) DrawCircleV(project(r),1.5f,WHITE);
    for (auto cp:track.checkpoints) DrawCircleV(project(cp),3,ORANGE);
    DrawRing(project(points[0]),3,5,0,360,16,mint);
    auto dot=[&](const Bird& b) {
        auto p=track.sample(b.current.distance).position;
        return project({p.x,p.z});
    };
    float mid=x+(route+w)*.5f;
    DrawLineEx({x+route,y+8},{x+route,y+h-8},1,muted);
    DrawLineEx({mid,y+9},{mid,y+h-9},1,Fade(muted,.45f));
    auto nearby=[&](const Bird& b,Color color) {
        float gap=b.current.distance-race.bird.current.distance;
        if (gap < -18 || gap > 43) return;
        Vector2 pos{mid+b.current.side*(w-route-12)/(2*Track::width),y+h*.72f-gap*h/90};
        DrawCircleV(pos,5,ink);
        DrawCircleV(pos,3.5f,color);
    };
    center("NEAR",int(mid),int(y+4),split ? 11 : 14,WHITE);
    float nearest=track.length()+1;
    auto finish=project(points[120]);
    DrawRectangle(int(finish.x)-4,int(finish.y)-4,8,8,WHITE);
    for (int i=0;i<race.field.count;++i) {
        auto p=dot(*race.field.racers[i].bird);
        float gap=race.field.racers[i].bird->current.distance-race.bird.current.distance;
        if (std::abs(gap)<std::abs(nearest)) nearest=gap;
        DrawCircleV(p,6,ink);
        Color color=i<race.field.bots ? GOLD : SKYBLUE;
        DrawCircleV(p,4,color);
        nearby(*race.field.racers[i].bird,color);
    }
    nearby(race.bird,mint);
    auto p=dot(race.bird);
    DrawCircleV(p,7,ink);
    DrawCircleV(p,5,mint);
    auto t=track.sample(race.bird.current.distance).tangent;
    DrawTriangle({p.x+12*t.x,p.y+12*t.z},{p.x+5*t.z,p.y-5*t.x},
                 {p.x-5*t.z,p.y+5*t.x},WHITE);
    if (race.field.count) {
        box({x,y+h,w,23},Fade(ink,.88f));
        center(TextFormat("Rival %.0f m %s",std::abs(nearest),nearest>=0 ? "ahead" : "back"),
               int(x+w*.5f),int(y+h+3),split ? 13 : 16,WHITE);
    }
}

void UI::hud(const RaceView& race, float countdownLeft) const {
    const auto& b=race.bird;
    int rank=race.field.place(b, race.finish);
    int total = race.field.count + 1;
    drawMap(race,race.player && total-race.field.bots==2);
    if (race.player && total - race.field.bots == 2) {
        DrawRectangleGradientV(0,0,640,140,Fade(ink,.88f),Fade(ink,0));
        DrawRectangleGradientV(0,554,640,166,Fade(ink,0),Fade(ink,.94f));
        DrawText(TextFormat("P%d",race.player),24,24,24,mint);
        DrawText(TextFormat("%d / %d",rank,total),24,54,30,WHITE);
        center(clockText(race.time),320,24,24,WHITE);
        center(race.track.name(),320,65,16,WHITE);
        float progress = std::min(1.f,b.current.distance/race.track.length());
        DrawRectangle(194,54,252,5,slate);
        DrawRectangle(194,54,int(252*progress),5,mint);
        DrawText("LAP 1/1",508,25,21,WHITE);
        DrawText(b.assist ? "ASSIST ON" : "ASSIST OFF",508,59,15,muted);
        DrawText(TextFormat("BOOST  %.0f%%",100*b.energy),24,630,18,mint);
        DrawRectangle(24,661,195,11,slate);
        DrawRectangle(24,661,int(195*b.energy),11,mint);
        DrawRectangle(24,676,int(195*b.draft),3,SKYBLUE);
        powerSlot(b,320,643);
        if (b.shield) center("SHIELD ACTIVE",320,575,18,SKYBLUE);
        italic(TextFormat("%.0f",b.speed*3.6),608,618,46,WHITE,1);
        italic("KM/H",608,668,16,mint,1);
        if (countdownLeft > 0) center(TextFormat("%d",int(std::ceil(countdownLeft))),320,282,104,mint);
        drawCharge(b,24,603);
        callouts(320);
        return;
    }
    DrawRectangleGradientV(0,0,1280,138,Fade(ink,.54f),Fade(ink,0));
    DrawRectangleGradientV(0,568,1280,152,Fade(ink,0),Fade(ink,.58f));
    if (race.player) DrawText(TextFormat("P%d",race.player),181,23,28,mint);
    DrawText("LAP 1/1",173,race.player ? 58 : 35,17,WHITE);
    powerSlot(b,330,47);
    italic("POSITION",46,25,13,lime);
    italic(TextFormat("%d",rank),44,38,52,WHITE);
    italic(TextFormat("/ %d", race.field.count+1),rank>=10 ? 108 : 81,67,17,WHITE);
    italic(clockText(race.time),640,24,19,WHITE,.5f);
    italic(race.track.name(),640,62,16,WHITE,.5f);
    DrawRectangle(498,49,284,5,ink);
    DrawRectangle(498,49,int(284*std::min(1.f,b.current.distance/race.track.length())),5,lime);
    for(int i=0;i<race.field.count;++i) {
        const auto& r=race.field.racers[i];
        float u=std::clamp(r.bird->current.distance/race.track.length(),0.f,1.f);
        DrawCircle(498+int(284*u),51,2.7f,r.color);
    }
    for(int i=0;i<3;++i) DrawCircle(1125+i*34,42,14,Fade(ink,.75f));
    DrawRectangle(1120,37,3,10,WHITE);
    DrawRectangle(1127,37,3,10,WHITE);
    DrawCircleLines(1159,42,6,b.assist?lime:GRAY);
    DrawCircle(1159,42,2,b.assist?lime:GRAY);
    DrawRing({1193,42},5,7,0,360*(1-b.cooldown/config::physics.rollCooldown),24,WHITE);
    italic(b.assist?"ASSIST ON":"ASSIST OFF",1206,65,13,b.assist?lime:WHITE,1);

    if(b.shield) italic("SKY SHIELD",49,621,15,SKYBLUE);
    italic("BOOST POWER",49,645,13,lime);
    DrawRectangle(48,664,240,8,Fade(ink,.8f));
    for(int i=0;i<10;++i) {
        float f=std::clamp(b.energy*10-i,0.f,1.f);
        if(f>0) DrawRectanglePro({48.f+24*i,664,22*f,7},{},0,lime);
    }
    if(b.draft>0) DrawRectangle(48,676,int(240*b.draft),3,SKYBLUE);
    italic(TextFormat("%.0f",b.speed*3.6),1227,615,52,b.boosting?lime:WHITE,1);
    italic("KM/H",1227,670,14,lime,1);
    italic(TextFormat("%.0f m",std::max(0.f,race.track.length()-b.current.distance)),640,654,14,WHITE,.5f);
    if (countdownLeft > 0) {
        const char* digit = TextFormat("%d",static_cast<int>(std::ceil(countdownLeft)));
        DrawCircle(640,340,86,Fade(ink,.82f));
        center(digit,640,285,110,mint);
    }
    drawCharge(b,49,595);
    callouts(640);
}

void UI::pause() const {
    DrawRectangle(0,0,1280,720,Fade(ink,.70f));
    box({376,81,528,560},panel);
    DrawRectangle(432,95,416,3,mint);
    center("RACE PAUSED",640,115,40,WHITE);
    const char* labels[]{"RESUME","RESTART","MASTER","SFX","MUSIC","QUIT TO MENU"};
    for (int i = 0; i < 6; ++i) {
        Rectangle r = row(i);
        if (i < 2 || i > 4) {
            button(r,labels[i],focus == i);
            continue;
        }
        box(r,focus == i ? slate : ink);
        int y = static_cast<int>(r.y)+31;
        float v = i == 4 ? music : volume[i-2];
        DrawText(labels[i],430,y-10,20,WHITE);
        DrawRectangle(608,y-3,190,6,muted);
        DrawRectangle(608,y-3,static_cast<int>(190*v),6,mint);
        DrawCircle(608+static_cast<int>(190*v),y,9,mint);
        DrawText(TextFormat("%.0f",v*100),816,y-10,19,WHITE);
    }
    center("ARROWS   Adjust     ENTER   Select     ESC   Resume",640,593,16,muted);
}

void UI::results(const RaceView& race) const {
    struct Row { const char* name; double time; bool estimate; bool player; };
    std::vector<Row> rows(race.field.count+1);
    const char* labels[]{"YOU","P1","P2","P3","P4"};
    rows[0] = {labels[race.player],race.time,false,true};
    for (int i = 0; i < race.field.count; ++i) {
        const auto& r = race.field.racers[i];
        double time = r.finish;
        if (!time && i < race.field.bots && i < int(race.forecast.racers.size()))
            time = race.forecast.racers[i].finish;
        rows[i+1] = {r.name,time,!r.finish && time>0,i >= race.field.bots};
    }
    std::stable_sort(rows.begin(),rows.end(),[](const Row& a, const Row& b) {
        return a.time > 0 && (b.time == 0 || a.time < b.time);
    });
    DrawRectangle(0,0,1280,720,Fade(ink,.65f));
    box({286,82,708,568},panel);
    DrawRectangle(340,92,600,3,mint);
    box({683,211,280,312},ink);
    int rank = 1;
    for (auto& row : rows) if (row.time && row.time < race.time) ++rank;
    center(TextFormat("%s   %s",labels[race.player],places[rank-1]),640,108,46,gold);
    if (race.player) center("TAB / RB    Switch player",640,624,16,muted);
    center(race.track.name(),640,168,21,muted);

    constexpr Color medal[]{gold,{203,220,239,255},{225,149,94,255}};
    for (int i = 0; i < int(rows.size()); ++i) {
        int y = 223+i*std::min(46,260/std::max(1,int(rows.size())-1));
        const auto& r = rows[i];
        if (i < 3) DrawCircle(370,y,12,medal[i]);
        center(TextFormat("%d",i+1),370,y-9,18,i < 3 ? ink : muted);
        DrawText(r.name,398,y-10,20,r.player ? mint : WHITE);
        const char* time = r.time ? clockText(r.time) : "...";
        if (r.estimate) DrawText("~",532,y-10,18,muted);
        DrawText(time,550,y-10,19,r.player ? mint : muted);
    }
    if (std::any_of(rows.begin(),rows.end(),[](const Row& row){ return row.estimate; }))
        DrawText("~ Estimated finish",350,501,16,muted);
    const auto& s = race.bird.score;
    DrawText("FINISH TIME",710,216,17,muted);
    DrawText(clockText(race.time),710,240,31,WHITE);
    DrawText("TOP SPEED",710,292,17,muted);
    DrawText(TextFormat("%.1f km/h",race.topSpeed*3.6),710,316,29,mint);
    DrawText(TextFormat("RINGS HIT    %d / %d",s.centers+s.clips,s.centers+s.clips+s.misses),710,372,19,gold);
    DrawText(TextFormat("Center    %d",s.centers),710,405,19,WHITE);
    DrawText(TextFormat("Clipped   %d",s.clips),710,434,19,WHITE);
    DrawText(TextFormat("Missed    %d",s.misses),710,463,19,WHITE);
    DrawText(TextFormat("%.1f%%     Best x%d",s.accuracy(),s.best),710,497,18,muted);
    bool won = record == (race.player ? race.player-1 : 0);
    center(TextFormat("%s    %.3f s",won ? "NEW BEST" : "BEST",best[race.track.id()]),640,193,17,gold);
    if (!cup) {
        button(resultBoxes[2],"CHANGE BIRD",focus == 2);
        button(resultBoxes[3],"CHANGE TRACK",focus == 3);
    }
    button(resultBoxes[0],cup ? (finalRound ? "STANDINGS" : "NEXT RACE") : "RACE AGAIN",focus == 0);
    button(resultBoxes[1],"MAIN MENU",focus == 1);
    if (!messages[0].empty()) {
        float t = messages[0].front().remaining;
        center("FINISH",640,28,static_cast<int>(30+10*t),Fade(mint,std::min(1.0f,t*3)));
    }
}

void UI::debug(const RaceView& race, double dt, int steps) const {
    const auto& b = race.bird;
    float distance = std::min(b.current.distance,race.track.length());
    box({14,190,314,395},Fade(ink,.94f));
    DrawText(TextFormat("%d FPS   %.2f ms   %d steps",GetFPS(),dt*1000,steps),30,206,18,mint);
    DrawText(TextFormat("%.1f m   %.1f%%",distance,100*distance/race.track.length()),30,235,18,WHITE);
    DrawText(TextFormat("%.2f m/s   Rings %.1f%%",b.speed,b.score.accuracy()),30,264,18,WHITE);
    DrawText(TextFormat("Assist %s   Particles %d",b.assist ? "ON" : "OFF",race.particles),30,293,18,WHITE);
    DrawText("AI SPEED CORRECTION",30,337,17,muted);
    for (int i = 0; i < race.field.bots; ++i) {
        const auto& r = race.field.racers[i];
        DrawText(TextFormat("%s   %+.2f%%",r.name,100*(r.correction-1)),30,367+30*i,18,r.color);
    }
}
