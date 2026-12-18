// Bird Racer by Syed Musab | MIT License
#include "Game.hpp"

int main() {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "BIRD RACER  -  VERSION " BIRD_VERSION "  -  BY SYED MUSAB");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(640,360);
    SetExitKey(KEY_NULL);
    {
        Game game;
        while (!game.quit && !WindowShouldClose()) game.frame(GetFrameTime());
    }
    CloseWindow();
    return 0;
}
