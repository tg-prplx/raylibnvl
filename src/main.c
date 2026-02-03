#include "game.h"
#include "raylib.h"

int main(void) {
#ifdef PRODUCTION_BUILD
    SetTraceLogLevel(LOG_WARNING);
#else
    SetTraceLogLevel(LOG_INFO);
#endif
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "raylibnvl");
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    SetTargetFPS(60);

    GameState game;
    game_init(&game);

    while (!WindowShouldClose() && game.running) {
        game_update(&game);
        game_draw(&game);
    }

    game_shutdown(&game);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
