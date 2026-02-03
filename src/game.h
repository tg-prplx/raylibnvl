#pragma once
#include <stdbool.h>
#include "raylib.h"
#include "scene.h"
#include "flags.h"

typedef struct {
    int sw;
    int sh;
} ScreenS;

typedef struct {
    float musicVolume;
    float textSpeed;
    bool fullscreen;
} Settings;

typedef enum {
    UI_MODE_SCENE = 0,
    UI_MODE_MENU = 1,
    UI_MODE_SETTINGS = 2
} UiMode;

typedef struct GameState {
    ScreenS screen;
    Scene scene;
    int sceneId;
    int dialogIndex;
    int selectedChoice;
    int shownChars;
    float shownFloat;
    bool textAnimating;
    bool showInterface;
    bool autoMode;
    float autoTimer;
    UiMode uiMode;
    int menuIndex;
    int settingsIndex;
    int saveSlot;
    bool inMiniGame;
    int miniUpdateRef;
    int miniDrawRef;
    bool inTopdown;
    int topdownExitScene;
    int topdownMapW;
    int topdownMapH;
    int topdownTileSize;
    int topdownPlayerX;
    int topdownPlayerY;
    int topdownLastX;
    int topdownLastY;
    int topdownTriggerRef;
    char* topdownMap;
    float statusTimer;
    char statusMessage[128];
    Settings settings;
    FlagStore flags;
    char assetRoot[256];
    int windowedW;
    int windowedH;
    int windowedX;
    int windowedY;
    int lastW;
    int lastH;
    Texture2D background;
    bool backgroundLoaded;
    Music music;
    bool musicLoaded;
    Font panelFont;
    Font menuFont;
    int pendingSceneId;
    bool running;
} GameState;

void game_init(GameState* g);
void game_update(GameState* g);
void game_draw(GameState* g);
void game_shutdown(GameState* g);

void game_request_scene(GameState* g, int id);
void game_set_hero(GameState* g, const char* name);
void game_set_dialog(GameState* g, const char* text);
void game_set_background(GameState* g, const char* path);
void game_set_music(GameState* g, const char* path);
void game_clear_choices(GameState* g);
void game_add_choice(GameState* g, const char* text, int nextId, const char* scriptPath);
void game_scene_select_choice(GameState* g, int index);
void game_save_slot(GameState* g, int slot);
void game_load_slot(GameState* g, int slot);
void ui_menu_action(GameState* g, int action);
void ui_settings_action(GameState* g, int action, int dir);
void game_start_topdown(GameState* g, const char* mapPath, int exitSceneId);
void game_stop_topdown(GameState* g);
