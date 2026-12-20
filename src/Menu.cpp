// Bird Racer by Syed Musab | MIT License
#include "Game.hpp"
#include "Credits.hpp"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
constexpr Color ink{8,15,35,255}, mint{70,239,211,255}, muted{204,222,248,255};
constexpr Rectangle backBox{60,630,180,52};

void center(const char* line, int y, int size, Color color) {
    DrawText(line, 640 - MeasureText(line, size)/2, y, size, color);
}

bool over(Rectangle box) {
    return CheckCollisionPointRec(menuMouse(), box);
}

int move() {
    return (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) -
           (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W));
}

bool moved() {
    Vector2 delta = GetMouseDelta();
    return delta.x != 0 || delta.y != 0;
}
}

void Game::background(float dt) {
    int steps = std::max(1, int(std::ceil(dt / config::timing.step)));
    float step = dt / steps;
    for (int i = 0; i < steps; ++i) {
        clock += step;
        auto& pos = demo.current;
        demo.speed = 19;
        pos.distance += step * demo.speed;
        pos.side = 3 * std::sin(clock*.72f);
        pos.height = 4 + 1.5f * std::sin(clock*1.2f);
        pos.bank = 12 * std::cos(clock*.72f);
        if (pos.distance > sky.length()-40) {
            pos.distance = 45;
            scene.reset(sky, demo);
        }
        scene.update(sky, demo, step);
    }
    scene.draw(sky, demo, 1, nullptr);
    DrawRectangleGradientH(0,0,830,720,Fade(ink,.98f),Fade(ink,0));
}

void Game::settings() {
    float* levels[]{&ui.volume[0], &ui.music, &ui.volume[1], &brightness};
    const char* labels[]{"Master volume","Music volume","SFX volume","Brightness",
                         "Fullscreen","Frame rate","Anti-aliasing","Water reflections","Bloom","Field of view","Reduce motion","Keyboard controls",
                         "Graphics quality","Finish replay","Race stats"};
    int rows = int(std::size(labels));
    bool active = state == next;
    bool click = active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    auto mouse = menuMouse();
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) slider = -1;
    int dy = ui.pad.y ? ui.pad.y : move();
    int dx = ui.pad.x;
    if (horizontal()<0 || IsKeyPressedRepeat(KEY_LEFT) || IsKeyPressedRepeat(KEY_A)) dx = -1;
    if (horizontal()>0 || IsKeyPressedRepeat(KEY_RIGHT) || IsKeyPressedRepeat(KEY_D)) dx = 1;
    if (active && slider < 0) cursor = (cursor + dy + rows) % rows;
    DrawRectangle(0,0,1280,720,Fade(ink,.72f));
    DrawRectangleRounded({186,18,908,610},.055f,8,Fade(ink,.85f));
    DrawText("SETTINGS",214,34,39,WHITE);
    DrawText("AUDIO    /    VIDEO    /    INPUT",710,47,20,mint);
    constexpr Color slate{40,61,101,255};
    for (int i=0; i<rows; ++i) {
        int y = 99 + i*36;
        Rectangle row{210,float(y-17),860,35};
        bool hit = over(row);
        if (active && hit && slider < 0 && (moved() || click)) {
            cursor = i;
            if ((i<4 || i==9) && click && mouse.x>=518 && mouse.x<=968) slider = i;
        }
        bool on = cursor == i;
        Color color = on ? mint : muted;
        DrawRectangleRounded(row,.22f,8,on ? slate : ink);
        DrawText(labels[i],235,y-11,23,on ? mint : WHITE);
        if (i==11) {
            DrawText("Edit bindings",530,y-10,20,color);
            if (active && on && (ui.pad.accept || menuEnter() || (click && hit))) {
                binding=true;
                ui.pad.reset();
            }
            continue;
        }
        if (i==9) {
            if (active && slider==9) scene.baseFov=45+45*(mouse.x-530)/426;
            else if (active && on) scene.baseFov+=dx;
            scene.baseFov=std::clamp(std::round(scene.baseFov),45.f,90.f);
            int w=int((scene.baseFov-45)*426/45);
            DrawRectangle(530,y-3,426,6,muted);
            DrawRectangle(530,y-3,w,6,color);
            DrawCircle(530+w,y,9,WHITE);
            DrawText(TextFormat("%.0f",scene.baseFov),978,y-10,20,WHITE);
            continue;
        }
        if (i<4) {
            float& value = *levels[i];
            float before = value;
            if (active && slider==i) value = (mouse.x-530)/426.f;
            else if (active && on && slider<0) value += dx*.05f;
            value = std::clamp(value,0.f,1.f);
            if (value != before) {
                audio.setLevels(ui.volume[0],ui.volume[1]);
                if (slider<0 || click) audio.play(Cue::Click);
            }
            DrawRectangle(530,y-3,426,6,Fade(WHITE,.25f));
            DrawRectangle(530,y-3,int(426*value),6,color);
            DrawCircle(530+int(426*value),y,9,WHITE);
            DrawText(TextFormat("%.0f%%",100*value),978,y-10,20,WHITE);
            continue;
        }
        bool high = i==4 ? fullscreen : i==5 ? fps==60 : i==6 ? scene.aa :
                    i==7 ? scene.reflections : i==8 ? scene.bloom : i==12 ? scene.high :
                    i==13 ? finishReplay : i==14 ? raceStats : scene.reduced;
        bool choice = high;
        if (active && on && slider<0) {
            if (dx) choice = dx>0;
            if (ui.pad.accept || menuEnter()) choice = !high;
            if (click && hit) choice = mouse.x<530 ? !high : mouse.x>=743;
        }
        if (choice != high) {
            if (i==4) toggleScreen();
            if (i==5) setRate(choice ? 60 : 30);
            if (i==6) scene.aa = choice;
            if (i==7) scene.reflections = choice;
            if (i==8) scene.bloom = choice;
            if (i==10) scene.reduced = choice;
            if (i==12) {
                scene.high=choice;
                scene.releaseReflection();
            }
            if (i==13) finishReplay=choice;
            if (i==14) raceStats=choice;
            audio.play(Cue::Click);
        }
        for (int j=0; j<2; ++j) {
            int x=530+218*j;
            bool selected = j==int(choice);
            const char* text = i==14 ? (j ? "3 seconds" : "Off") :
                               i==12 ? (j ? "High" : "Balanced") : i==5 ? (j ? "60 FPS" : "30 FPS") :
                               j ? (i==6 ? "4x" : "On") : "Off";
            DrawRectangleRounded({float(x),float(y-16),208,32},.3f,6,selected ? color : Fade(WHITE,.09f));
            DrawText(text,x+104-MeasureText(text,18)/2,y-9,18,selected ? ink : WHITE);
        }
    }
    center("Left / Right   Adjust      Enter / A   Toggle      F11   Fullscreen",643,18,muted);
}

void Game::menu(float dt) {
    if (binding) return keyMenu();
    bool active = state == next;
    bool click = active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (active && state != Screen::HOME && state != Screen::TRACK_SELECT &&
        state != Screen::CHARACTER_SELECT &&
        (IsKeyPressed(KEY_ESCAPE) || ui.pad.back || (click && over(backBox)))) {
        back();
        active = click = false;
    }
    if (state == Screen::CHARACTER_SELECT || state == Screen::TRACK_SELECT) {
        ui.select(scene, state == Screen::CHARACTER_SELECT ? choosing+1 : 0, count, mode==5);
        return;
    }
    background(dt);
    if (state == Screen::MODE_SELECT) modes(active);
    else if (state == Screen::SETTINGS) settings();
    else if (state == Screen::CREDITS) {
        DrawRectangle(0,0,1280,720,Fade(ink,.72f));
        scroll += dt*37;
        if (scroll > 720 + 44*std::size(credits)) scroll = 0;
        BeginScissorMode(0,40,1280,550);
        for (int i = 0; i < int(std::size(credits)); ++i) {
            bool title = i == 0 || credits[i-1][0] == 0;
            center(credits[i],int(485-scroll)+44*i,title ? 32 : 23,title ? mint : WHITE);
        }
        EndScissorMode();
    } else {
        const char* options[]{"Play","Audio and Video Settings","Credits","Quit"};
        int n = 4;
        DrawRectangleGradientH(0,0,620,720,Fade(ink,.76f),Fade(ink,0));
        DrawText("FLIGHT SERIES    /    " BIRD_VERSION,68,37,19,mint);
        DrawText("BIRD",62,65,84,WHITE);
        DrawText("RACER",62,143,96,mint);
        DrawRectangle(69,252,78,5,mint);
        DrawText("TEN COURSES    /    TEN BIRDS",167,246,17,WHITE);
        DrawText("Created by Syed Musab",68,275,20,mint);
        bool escape = active && (IsKeyPressed(KEY_ESCAPE) || ui.pad.back);
        if (escape) cursor = 3;
        int old = cursor;
        if (active && !escape) cursor = (cursor + (ui.pad.y ? ui.pad.y : move()) + n) % n;
        bool select = active && (menuEnter() || ui.pad.accept);
        for (int i = 0; i < n; ++i) {
            Rectangle box{65,312.f+74*i,440,62};
            if (active && !escape && over(box) && (moved() || click)) {
                cursor = i;
                if (click) select = true;
            }
            bool on = cursor == i;
            int y = int(box.y)+19;
            DrawRectangleRounded(box,.28f,8,on ? mint : Fade(ink,.91f));
            DrawText(TextFormat("0%d",i+1),82,y+3,18,on ? ink : mint);
            DrawText(options[i],124,y,25,on ? ink : WHITE);
            DrawText(">",463,y,24,on ? ink : mint);
        }
        if (cursor != old) audio.play(Cue::Hover);
        DrawText("W / S    Navigate      ENTER / A    Select",69,626,18,WHITE);
        if (select && !escape) {
            if (cursor == 3) { quit = true; return; }
            Screen pages[]{Screen::MODE_SELECT,Screen::SETTINGS,Screen::CREDITS};
            go(pages[cursor]);
        }
    }
    if (state != Screen::HOME) {
        DrawRectangleRounded(backBox,.25f,8,over(backBox) ? mint : ink);
        DrawText("ESC   Back",84,645,21,over(backBox) ? ink : WHITE);
    }
}

void Game::modes(bool active) {
    const char* titles[]{"1 Player + Bots","2 Players Split-Screen",
                         "2 Players Split-Screen + Bots","3 Players + Bots","4 Players + Bots","Time Trial","Championship"};
    DrawRectangle(0,0,1280,720,Fade(ink,.48f));
    DrawText("RACE MODE",62,60,60,WHITE);
    DrawText("W / S    Navigate      ENTER / A    Select",66,139,18,muted);
    bool click = active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool select = active && (menuEnter() || ui.pad.accept);
    int old = cursor;
    if (active) cursor = (cursor + (ui.pad.y ? ui.pad.y : move()) + 7) % 7;
    for (int i = 0; i < 7; ++i) {
        Rectangle row{64,176.f+i*49,505,44};
        if (active && over(row) && (moved() || click)) {
            cursor = i;
            if (click) select = true;
        }
        bool on = cursor == i;
        DrawRectangleRounded(row,.2f,8,on ? mint : Fade(ink,.95f));
        DrawText(titles[i],84,int(row.y)+11,22,on ? ink : WHITE);
    }
    if (cursor != old) audio.play(Cue::Hover);
    Rectangle minus{348,531,54,49}, plus{507,531,54,49};
    if (cursor != 1 && cursor != 5) {
        int change = ui.pad.x ? ui.pad.x : horizontal();
        if (click) change = over(plus) - over(minus);
        if (active && change) {
            bots = std::clamp(bots+change,1,config::maxBots);
            audio.play(Cue::Click);
        }
        DrawRectangleRounded({64,525,505,61},.2f,8,ink);
        DrawText("BOTS",84,545,22,mint);
        DrawText("Left / Right",173,548,17,muted);
        for (auto r : {minus,plus}) DrawRectangleRounded(r,.2f,8,over(r) ? mint : muted);
        DrawText("-",367,542,26,ink);
        DrawText("+",525,542,26,ink);
        DrawText(TextFormat("%d",bots),447,542,26,WHITE);
    } else DrawText(cursor==5 ? "Solo    /    Best ghost" : "Head-to-head    /    No bots",70,548,21,mint);
    DrawRectangleRounded({604,116,620,469},.07f,8,Fade(ink,.95f));
    DrawText("CONTROLS    /    AUTO THROTTLE",628,145,24,mint);
    keyTable(617,185);
    int pads = 0;
    for (int i=0;i<4;++i) pads+=IsGamepadAvailable(i);
    bool ready = cursor>=5 || cursor < 3 || pads >= cursor-2;
    const char* hint = cursor>=5 ? "Solo    /    Keyboard or first pad" : cursor < 3 ? "First pad: P1    /    Second pad: P2" :
                       "First pad: P3    /    Second pad: P4";
    DrawText(ready ? hint : "Connect another gamepad to start",628,537,19,ready ? muted : YELLOW);
    if (panelError) DrawText("Split-screen unavailable. Try solo or restart the game.",605,625,19,YELLOW);
    if (select && ready) {
        panelError = false;
        mode = cursor;
        round=0;
        std::fill_n(points,8,0);
        count = mode>=5 || mode == 0 ? 1 : std::max(2,mode);
        choosing = 0;
        go(Screen::CHARACTER_SELECT);
    }
}

void Keys::bind(int index,int key) {
    if (key==KEY_P || !(key==KEY_SPACE || key==KEY_COMMA || key==KEY_PERIOD || key==KEY_SLASH ||
        (key>=KEY_ZERO && key<=KEY_NINE) || (key>=KEY_A && key<=KEY_Z) ||
        key==KEY_ENTER || (key>=KEY_RIGHT && key<=KEY_UP) ||
        key==KEY_LEFT_SHIFT || key==KEY_RIGHT_SHIFT || key==KEY_LEFT_CONTROL || key==KEY_RIGHT_CONTROL)) return;
    for (int& other : code) {
        if (other==key) {
            std::swap(other,code[index]);
            return;
        }
    }
    code[index]=key;
}

std::string Keys::label(int index) const {
    switch (code[index]) {
    case KEY_SPACE: return "Space";
    case KEY_ENTER: return "Enter";
    case KEY_UP: return "Up";
    case KEY_DOWN: return "Down";
    case KEY_LEFT: return "Left";
    case KEY_RIGHT: return "Right";
    case KEY_LEFT_SHIFT: return "L Shift";
    case KEY_RIGHT_SHIFT: return "R Shift";
    case KEY_LEFT_CONTROL: return "L Ctrl";
    case KEY_RIGHT_CONTROL: return "R Ctrl";
    default: return std::string(1,char(code[index]));
    }
}

void Game::keyTable(int x,int y) {
    const char* names[]{"Pitch up","Pitch down","Left","Right","Powerup","Boost",
                        "Brake / drift","Roll left","Roll right","Assist"};
    const char* pad[]{"Stick up","Stick down","Stick X","Stick X","X","A","LT","LB","RB","Y"};
    DrawRectangle(x,y,548,342,Fade(ink,.92f));
    DrawText("Action",x+12,y+6,18,mint);
    DrawText("P1",x+196,y+6,18,mint);
    DrawText("P2",x+311,y+6,18,mint);
    DrawText("Pad",x+428,y+6,18,mint);
    for (int i=0;i<10;++i) {
        int top=y+33+i*30;
        DrawText(names[i],x+12,top,20,muted);
        DrawText(pad[i],x+428,top,20,WHITE);
        for (int j=0;j<2;++j) {
            bool on=binding && i==keyRow && j==keyPlayer;
            int left=x+196+j*115;
            if (on) DrawRectangle(left-6,top-3,104,24,mint);
            DrawText(on && listening ? "..." : keys.label(i+(i>=7)+j*11).c_str(),left,top,20,on ? ink : WHITE);
        }
    }
}

void Game::hints(int player) const {
    int width=count==2 ? 640 : 1280;
    int size=count==2 ? 18 : 29;
    int top=count==2 ? 464 : 475;
    bool pad=players[player].pad>=0;
    int offset=player*11;
    auto key=[&](int i) { return keys.label(offset+i); };
    std::string first,second;
    if (player<2) {
        first="Pitch "+key(0)+"/"+key(1)+"    Steer "+key(2)+"/"+key(3)+"    Brake "+key(6);
        second="Item "+key(4)+"    Boost "+key(5)+"    Roll "+key(8)+"/"+key(9)+"    Assist "+key(10);
    }
    if (player>=2 || (pad && elapsed>=2.5)) {
        first="Left stick   Fly       LT   Brake       X   Item";
        second="A   Boost       LB/RB   Roll       Y   Assist";
    }
    while (MeasureText(first.c_str(),size)>width-40 || MeasureText(second.c_str(),size)>width-40) --size;
    DrawRectangle(10,top-7,width-20,2*size+22,Fade(ink,.85f));
    DrawText(first.c_str(),(width-MeasureText(first.c_str(),size))/2,top,size,mint);
    DrawText(second.c_str(),(width-MeasureText(second.c_str(),size))/2,top+size+7,size,WHITE);
}

void Game::keyMenu() {
    ClearBackground(ink);
    center("Keyboard controls",75,42,mint);
    bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool back=ui.pad.back || IsKeyPressed(KEY_ESCAPE) || (click && over(backBox));
    if (back) {
        if (!listening) binding=false;
        listening=false;
        ui.pad.reset();
    } else if (listening) {
        int key=GetKeyPressed();
        if (key && !altDown() && key!=KEY_F11) {
            int index=keyRow+(keyRow>=7)+11*keyPlayer;
            keys.bind(index,key);
            listening=keys.code[index]!=key;
        }
    } else {
        keyRow=(keyRow+10+move()+ui.pad.y)%10;
        if (ui.pad.x || horizontal()) keyPlayer=1-keyPlayer;
        listening=ui.pad.accept || menuEnter();
        for (int i=0;i<20;++i) {
            if (click && over({556.f+115*(i/10),190.f+30*(i%10),110,27})) {
                keyRow=i%10;
                keyPlayer=i/10;
                listening=true;
            }
        }
        if (listening) while (GetKeyPressed()) {}
    }
    keyTable(366,160);
    center(listening ? "Press a key    /    Esc cancels" : "Arrows to choose    /    Enter or click to rebind",540,22,WHITE);
    center("Used keys swap places. P is reserved for pause.",584,19,muted);
    DrawText("Esc    Back",60,640,23,WHITE);
}
