// Bird Racer by Syed Musab | MIT License
#pragma once

#include <raylib.h>
#include <algorithm>
#include <cmath>

inline Rectangle screenBox(int width, int height) {
    float scale = std::min(std::max(width,1)/1280.f, std::max(height,1)/720.f);
    float w = 1280*scale, h = 720*scale;
    return {(width-w)/2, (height-h)/2, w, h};
}

inline int horizontal() {
    return (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) -
           (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A));
}

inline bool altDown() {
    return IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
}

inline bool menuEnter() {
    return IsKeyPressed(KEY_ENTER) && !altDown();
}

inline Vector2 menuMouse(Vector2 p = GetMousePosition(), int width = GetScreenWidth(), int height = GetScreenHeight()) {
    auto box = screenBox(width,height);
    return {(p.x-box.x)*1280/box.width, (p.y-box.y)*720/box.height};
}

struct MenuInput {
    int x = 0, y = 0;
    bool accept = false, back = false, start = false, next = false;

    void reset() {
        x = y = 0;
        accept = back = start = next = false;
        for (auto& pad : pads) pad.blocked = pad.direction != 0;
    }

    void read(float dt) {
        x = y = 0;
        accept = back = start = next = false;
        for (int i=0; i<4; ++i) {
            auto& pad = pads[i];
            if (!IsGamepadAvailable(i)) {
                pad = {};
                continue;
            }
            auto down = [i](int key) { return IsGamepadButtonDown(i,key); };
            bool a = down(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            bool b = down(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
            bool pause = down(GAMEPAD_BUTTON_MIDDLE_RIGHT);
            bool rb = down(GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
            accept |= a && !pad.a;
            back |= b && !pad.b;
            start |= pause && !pad.pause;
            next |= rb && !pad.rb;
            pad.a = a;
            pad.b = b;
            pad.pause = pause;
            pad.rb = rb;

            int dx = down(GAMEPAD_BUTTON_LEFT_FACE_RIGHT) - down(GAMEPAD_BUTTON_LEFT_FACE_LEFT);
            int dy = down(GAMEPAD_BUTTON_LEFT_FACE_DOWN) - down(GAMEPAD_BUTTON_LEFT_FACE_UP);
            if (!dx && !dy) {
                float u = GetGamepadAxisMovement(i,GAMEPAD_AXIS_LEFT_X);
                float v = GetGamepadAxisMovement(i,GAMEPAD_AXIS_LEFT_Y);
                if (std::max(std::abs(u),std::abs(v)) > .45f) {
                    if (std::abs(u)>std::abs(v)) dx = u>0 ? 1 : -1;
                    else dy = v>0 ? 1 : -1;
                }
            }
            int direction = dy ? 2*dy : dx;
            if (!direction) {
                pad.blocked = false;
                pad.direction = 0;
                continue;
            }
            if (pad.blocked) continue;
            pad.wait -= dt;
            bool changed = direction != pad.direction;
            if (!changed && pad.wait>0) continue;
            pad.wait = changed ? .38f : .12f;
            pad.direction = direction;
            if (!x && !y) {
                x = dy ? 0 : dx;
                y = dy;
            }
        }
    }

private:
    struct Pad {
        bool a=false, b=false, pause=false, rb=false, blocked=false;
        int direction=0;
        float wait=0;
    };
    Pad pads[4]{};
};
