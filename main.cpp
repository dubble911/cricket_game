#include "CricketEngine.h"
#include <ctime>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

static Game* g_game = nullptr;

static void MainLoopCallback() {
    if (g_game) {
        g_game->runFrame();
    }
}

int main() {
    SetRandomSeed((unsigned int)time(nullptr));

    Game game;
    g_game = &game;

    InitWindow(game.getScreenWidth(), game.getScreenHeight(), "Virtual Cricket Championship");

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(MainLoopCallback, 60, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        game.runFrame();
    }
#endif

    CloseWindow();
    return 0;
}
