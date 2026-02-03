#include "game.h"
#include "addtnl.h"
#include "interfaceConfig.h"
#include "scene.h"
#include "save.h"
#include "lua_scripting.h"
#include "ui.h"
#include "raylib.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static LuaContext gLua;

static char* dup_text(const char* src) {
    size_t len = strlen(src);
    char* out = malloc(len + 1);
    memcpy(out, src, len + 1);
    return out;
}

static bool is_absolute_path(const char* path) {
    if (!path || !path[0]) return false;
    if (path[0] == '/' || path[0] == '\\') return true;
    if (strlen(path) > 2 && ((path[1] == ':' && (path[2] == '\\' || path[2] == '/')))) return true;
    return false;
}

static const char* strip_assets_prefix(const char* path) {
    const char* prefix = "assets/";
    size_t len = strlen(prefix);
    if (strncmp(path, prefix, len) == 0) return path + len;
    return path;
}

static bool has_font_file(const char* dir) {
    if (!dir || !dir[0]) return false;
    if (!DirectoryExists(dir)) return false;
    FilePathList list = LoadDirectoryFiles(dir);
    bool found = false;
    for (unsigned int i = 0; i < list.count; i++) {
        const char* p = list.paths[i];
        const char* ext = GetFileExtension(p);
        if (ext && (strcmp(ext, ".ttf") == 0 || strcmp(ext, ".otf") == 0)) {
            found = true;
            break;
        }
    }
    UnloadDirectoryFiles(list);
    return found;
}

static bool has_subdir(const char* base, const char* sub) {
    if (!base || !base[0]) return false;
    char path[256];
    snprintf(path, sizeof(path), "%s/%s", base, sub);
    return DirectoryExists(path);
}

static void pick_asset_root(GameState* g) {
    const char* env = getenv("RAYLIBNVL_ASSETS");
    if (env && DirectoryExists(env)) {
        snprintf(g->assetRoot, sizeof(g->assetRoot), "%s", env);
        return;
    }

    const char* appDir = GetApplicationDirectory();
    if (appDir && appDir[0] != '\0') {
        char appAssets[256];
        snprintf(appAssets, sizeof(appAssets), "%s/assets", appDir);
        if (DirectoryExists(appAssets)) {
            snprintf(g->assetRoot, sizeof(g->assetRoot), "%s", appAssets);
            return;
        }
        char appResources[256];
        snprintf(appResources, sizeof(appResources), "%s../Resources/assets", appDir);
        if (DirectoryExists(appResources)) {
            snprintf(g->assetRoot, sizeof(g->assetRoot), "%s", appResources);
            return;
        }
    }

    const char* candidates[] = { "assets", "../assets", "build/assets" };
    const int count = (int)(sizeof(candidates) / sizeof(candidates[0]));
    g->assetRoot[0] = '\0';

    for (int i = 0; i < count; i++) {
        char fontDir[256];
        snprintf(fontDir, sizeof(fontDir), "%s/fonts", candidates[i]);
        if (has_font_file(fontDir)) {
            snprintf(g->assetRoot, sizeof(g->assetRoot), "%s", candidates[i]);
            return;
        }
    }
    for (int i = 0; i < count; i++) {
        if (has_subdir(candidates[i], "scenes")) {
            snprintf(g->assetRoot, sizeof(g->assetRoot), "%s", candidates[i]);
            return;
        }
    }
    for (int i = 0; i < count; i++) {
        if (DirectoryExists(candidates[i])) {
            snprintf(g->assetRoot, sizeof(g->assetRoot), "%s", candidates[i]);
            return;
        }
    }
}

static char* find_any_font(GameState* g) {
    if (g->assetRoot[0] == '\0') return NULL;
    char fontDir[256];
    snprintf(fontDir, sizeof(fontDir), "%s/fonts", g->assetRoot);
    if (!DirectoryExists(fontDir)) return NULL;
    FilePathList list = LoadDirectoryFiles(fontDir);
    char* result = NULL;
    for (unsigned int i = 0; i < list.count; i++) {
        const char* p = list.paths[i];
        const char* ext = GetFileExtension(p);
        if (ext && (strcmp(ext, ".ttf") == 0 || strcmp(ext, ".otf") == 0)) {
            result = dup_text(p);
            break;
        }
    }
    UnloadDirectoryFiles(list);
    return result;
}

static char* find_any_image(GameState* g) {
    if (g->assetRoot[0] == '\0') return NULL;
    char imgDir[256];
    snprintf(imgDir, sizeof(imgDir), "%s/images", g->assetRoot);
    if (!DirectoryExists(imgDir)) return NULL;
    FilePathList list = LoadDirectoryFiles(imgDir);
    char* result = NULL;
    for (unsigned int i = 0; i < list.count; i++) {
        const char* p = list.paths[i];
        const char* ext = GetFileExtension(p);
        if (!ext) continue;
        if (strcmp(ext, ".png") == 0 || strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) {
            result = dup_text(p);
            break;
        }
    }
    UnloadDirectoryFiles(list);
    return result;
}

static char* resolve_asset_path(GameState* g, const char* path) {
    if (!path || !path[0]) return NULL;
    if (FileExists(path)) return dup_text(path);
    if (!is_absolute_path(path) && g->assetRoot[0] != '\0') {
        char joined[256];
        const char* rel = strip_assets_prefix(path);
        snprintf(joined, sizeof(joined), "%s/%s", g->assetRoot, rel);
        if (FileExists(joined)) return dup_text(joined);
    }
    return dup_text(path);
}

static void update_screen(GameState* g) {
    g->screen.sw = GetScreenWidth();
    g->screen.sh = GetScreenHeight();
}

static void resolution_control(GameState* g) {
    if (g->settings.fullscreen || IsWindowFullscreen()) {
        g->lastW = g->screen.sw;
        g->lastH = g->screen.sh;
        return;
    }
    if (g->screen.sw != g->lastW || g->screen.sh != g->lastH) {
        if (g->screen.sw != g->lastW) {
            g->screen.sh = (int)(g->screen.sw * 9.0f / 16.0f);
        }
        else {
            g->screen.sw = (int)(g->screen.sh * 16.0f / 9.0f);
        }
        SetWindowSize(g->screen.sw, g->screen.sh);
        g->lastW = g->screen.sw;
        g->lastH = g->screen.sh;
    }
}

static void unload_background(GameState* g) {
    if (g->backgroundLoaded) {
        UnloadTexture(g->background);
        g->backgroundLoaded = false;
    }
}

static void unload_music(GameState* g) {
    if (g->musicLoaded) {
        StopMusicStream(g->music);
        UnloadMusicStream(g->music);
        g->musicLoaded = false;
    }
}

static void load_background(GameState* g) {
    unload_background(g);
    if (!g->scene.imagePath || !FileExists(g->scene.imagePath)) {
        char* fallback = find_any_image(g);
        if (fallback) {
            free(g->scene.imagePath);
            g->scene.imagePath = fallback;
        }
    }
    if (!g->scene.imagePath || !FileExists(g->scene.imagePath)) return;
    g->background = LoadTexture(g->scene.imagePath);
    g->backgroundLoaded = g->background.id != 0;
}

static void load_music(GameState* g) {
    unload_music(g);
    if (!g->scene.musicPath || !FileExists(g->scene.musicPath)) return;
    g->music = LoadMusicStream(g->scene.musicPath);
    g->musicLoaded = g->music.stream.buffer != NULL;
    if (g->musicLoaded) {
        SetMusicVolume(g->music, g->settings.musicVolume);
        PlayMusicStream(g->music);
    }
}

static void topdown_clear(GameState* g) {
    free(g->topdownMap);
    g->topdownMap = NULL;
    g->topdownMapW = 0;
    g->topdownMapH = 0;
    g->topdownPlayerX = 0;
    g->topdownPlayerY = 0;
}

static bool topdown_load_map(GameState* g, const char* path) {
    topdown_clear(g);
    if (!path || !FileExists(path)) return false;

    char* text = LoadFileText(path);
    if (!text) return false;

    int width = 0;
    int height = 0;
    int lineLen = 0;
    for (const char* p = text; *p; p++) {
        if (*p == '\r') continue;
        if (*p == '\n') {
            if (lineLen > width) width = lineLen;
            lineLen = 0;
            height++;
        }
        else {
            lineLen++;
        }
    }
    if (lineLen > 0) {
        if (lineLen > width) width = lineLen;
        height++;
    }

    if (width <= 0 || height <= 0) {
        UnloadFileText(text);
        return false;
    }

    g->topdownMapW = width;
    g->topdownMapH = height;
    g->topdownMap = malloc((size_t)width * (size_t)height);
    memset(g->topdownMap, '.', (size_t)width * (size_t)height);

    int x = 0;
    int y = 0;
    for (const char* p = text; *p && y < height; p++) {
        if (*p == '\r') continue;
        if (*p == '\n') {
            x = 0;
            y++;
            continue;
        }
        if (x >= width) continue;
        char c = *p;
        if (c == 'S') {
            g->topdownPlayerX = x;
            g->topdownPlayerY = y;
            g->topdownMap[y * width + x] = '.';
        }
        else if (c == '#' || c == '.' || c == 'E') {
            g->topdownMap[y * width + x] = c;
        }
        else {
            g->topdownMap[y * width + x] = c;
        }
        x++;
    }

    UnloadFileText(text);
    return true;
}

static void topdown_update(GameState* g) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        g->uiMode = UI_MODE_MENU;
        return;
    }
    int dx = 0;
    int dy = 0;
    if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) dy = -1;
    else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) dy = 1;
    else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) dx = -1;
    else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) dx = 1;

    if (dx != 0 || dy != 0) {
        int nx = g->topdownPlayerX + dx;
        int ny = g->topdownPlayerY + dy;
        if (nx >= 0 && ny >= 0 && nx < g->topdownMapW && ny < g->topdownMapH) {
            char tile = g->topdownMap[ny * g->topdownMapW + nx];
            if (tile != '#') {
                g->topdownPlayerX = nx;
                g->topdownPlayerY = ny;
            }
        }
    }

    if (g->topdownPlayerX != g->topdownLastX || g->topdownPlayerY != g->topdownLastY) {
        char tile = g->topdownMap[g->topdownPlayerY * g->topdownMapW + g->topdownPlayerX];
        bool handled = false;
        if (tile != '.' && tile != '#') {
            if (!lua_call_topdown_trigger(&gLua, g, tile, g->topdownPlayerX, g->topdownPlayerY, &handled)) {
                handled = true;
            }
            if (!handled && tile == 'E' && g->topdownExitScene >= 0) {
                g->inTopdown = false;
                topdown_clear(g);
                game_request_scene(g, g->topdownExitScene);
            }
        }
        g->topdownLastX = g->topdownPlayerX;
        g->topdownLastY = g->topdownPlayerY;
    }
}

static void topdown_draw(GameState* g) {
    if (!g->topdownMap || g->topdownMapW <= 0 || g->topdownMapH <= 0) return;
    int tile = g->topdownTileSize > 0 ? g->topdownTileSize : 32;
    int mapWpx = g->topdownMapW * tile;
    int mapHpx = g->topdownMapH * tile;
    int offX = (g->screen.sw - mapWpx) / 2;
    int offY = (g->screen.sh - mapHpx) / 2;

    for (int y = 0; y < g->topdownMapH; y++) {
        for (int x = 0; x < g->topdownMapW; x++) {
            char t = g->topdownMap[y * g->topdownMapW + x];
            Color c = (t == '#') ? (Color){30, 30, 30, 255} : (Color){70, 70, 70, 255};
            if (t == 'E') c = (Color){60, 120, 60, 255};
            else if (t != '.' && t != '#') c = (Color){80, 80, 120, 255};
            DrawRectangle(offX + x * tile, offY + y * tile, tile, tile, c);
        }
    }
    DrawRectangle(offX + g->topdownPlayerX * tile + 6, offY + g->topdownPlayerY * tile + 6, tile - 12, tile - 12, (Color){200, 200, 0, 255});
    DrawTextEx(g->menuFont, "WASD/Arrows: move   Esc: Menu", (Vector2){(float)offX, (float)(offY + mapHpx + 8)}, 20.0f, 1.0f, RAYWHITE);
}

static void reset_text(GameState* g) {
    g->shownFloat = 0.0f;
    g->shownChars = 0;
    g->textAnimating = true;
}

static void apply_scene_defaults(GameState* g) {
    if (!g->scene.heroName) g->scene.heroName = dup_text("Unknown");
    if (!g->scene.dialog || g->scene.dialogCount == 0) {
        g->scene.dialog = malloc(sizeof(char*));
        g->scene.dialog[0] = dup_text("");
        g->scene.dialogCount = 1;
    }
}

static void apply_scene_autoload(GameState* g) {
    if (!g->scene.imagePath || g->scene.imagePath[0] == '\0') {
        char path[256];
        if (g->assetRoot[0] != '\0') snprintf(path, sizeof(path), "%s/images/%d.png", g->assetRoot, g->sceneId);
        else snprintf(path, sizeof(path), "assets/images/%d.png", g->sceneId);
        if (FileExists(path)) g->scene.imagePath = dup_text(path);
    }
    if (!g->scene.musicPath || g->scene.musicPath[0] == '\0') {
        char path[256];
        if (g->assetRoot[0] != '\0') snprintf(path, sizeof(path), "%s/music/%d.ogg", g->assetRoot, g->sceneId);
        else snprintf(path, sizeof(path), "assets/music/%d.ogg", g->sceneId);
        if (FileExists(path)) g->scene.musicPath = dup_text(path);
    }
    if (!g->scene.scriptPath || g->scene.scriptPath[0] == '\0') {
        char path[256];
        if (g->assetRoot[0] != '\0') snprintf(path, sizeof(path), "%s/scripts/%d.lua", g->assetRoot, g->sceneId);
        else snprintf(path, sizeof(path), "assets/scripts/%d.lua", g->sceneId);
        if (FileExists(path)) g->scene.scriptPath = dup_text(path);
    }
}

static void validate_scene(GameState* g) {
    if (!g->scene.heroName || g->scene.heroName[0] == '\0') {
        TraceLog(LOG_WARNING, "Scene %d: heroName is empty", g->sceneId);
    }
    if (!g->scene.dialog || g->scene.dialogCount == 0) {
        TraceLog(LOG_WARNING, "Scene %d: dialog is empty", g->sceneId);
    }
    for (int i = 0; i < g->scene.choiceCount; i++) {
        if (!g->scene.choices[i].text || g->scene.choices[i].text[0] == '\0') {
            TraceLog(LOG_WARNING, "Scene %d: choice %d has empty text", g->sceneId, i);
        }
        if (g->scene.choices[i].nextSceneId < 0 && !g->scene.choices[i].scriptPath) {
            TraceLog(LOG_WARNING, "Scene %d: choice %d has no next/script", g->sceneId, i);
        }
    }
    if (g->scene.imagePath && g->scene.imagePath[0] != '\0' && !FileExists(g->scene.imagePath)) {
        TraceLog(LOG_WARNING, "Scene %d: image not found: %s", g->sceneId, g->scene.imagePath);
    }
    if (g->scene.musicPath && g->scene.musicPath[0] != '\0' && !FileExists(g->scene.musicPath)) {
        TraceLog(LOG_WARNING, "Scene %d: music not found: %s", g->sceneId, g->scene.musicPath);
    }
    if (g->scene.scriptPath && g->scene.scriptPath[0] != '\0' && !FileExists(g->scene.scriptPath)) {
        TraceLog(LOG_WARNING, "Scene %d: script not found: %s", g->sceneId, g->scene.scriptPath);
    }
}

static void load_scene(GameState* g, int id) {
    char err[256] = {0};
    scene_free(&g->scene);
    scene_init(&g->scene);
    if (!scene_load_from_id(&g->scene, g->assetRoot, id, err, sizeof(err))) {
        TraceLog(LOG_WARNING, "%s", err[0] ? err : "Failed to load scene");
        snprintf(g->statusMessage, sizeof(g->statusMessage), "%s", err[0] ? err : "Scene load failed");
        g->statusTimer = 2.5f;
        g->scene.heroName = dup_text("Unknown");
        g->scene.dialog = malloc(sizeof(char*));
        g->scene.dialog[0] = dup_text("Missing scene file.");
        g->scene.dialogCount = 1;
    }
    apply_scene_defaults(g);
    g->sceneId = id;
    apply_scene_autoload(g);
    validate_scene(g);
    TraceLog(LOG_INFO, "Scene %d loaded: dialogs=%d choices=%d", g->sceneId, g->scene.dialogCount, g->scene.choiceCount);
    snprintf(g->statusMessage, sizeof(g->statusMessage), "Scene %d: dialogs=%d choices=%d", g->sceneId, g->scene.dialogCount, g->scene.choiceCount);
    g->statusTimer = 2.0f;
    if (g->scene.imagePath) {
        char* resolved = resolve_asset_path(g, g->scene.imagePath);
        free(g->scene.imagePath);
        g->scene.imagePath = resolved;
    }
    if (g->scene.musicPath) {
        char* resolved = resolve_asset_path(g, g->scene.musicPath);
        free(g->scene.musicPath);
        g->scene.musicPath = resolved;
    }
    if (g->scene.scriptPath) {
        char* resolved = resolve_asset_path(g, g->scene.scriptPath);
        free(g->scene.scriptPath);
        g->scene.scriptPath = resolved;
    }
    for (int i = 0; i < g->scene.choiceCount; i++) {
        if (g->scene.choices[i].scriptPath) {
            char* resolved = resolve_asset_path(g, g->scene.choices[i].scriptPath);
            free(g->scene.choices[i].scriptPath);
            g->scene.choices[i].scriptPath = resolved;
        }
    }
    g->dialogIndex = 0;
    g->selectedChoice = 0;
    reset_text(g);
    g->autoTimer = 0.0f;
    load_background(g);
    load_music(g);

    if (g->scene.scriptPath && FileExists(g->scene.scriptPath)) {
        lua_run_script(&gLua, g, g->scene.scriptPath);
    }
    if (g->pendingSceneId >= 0) {
        int next = g->pendingSceneId;
        g->pendingSceneId = -1;
        load_scene(g, next);
    }
}

void game_request_scene(GameState* g, int id) {
    g->pendingSceneId = id;
}

void game_set_hero(GameState* g, const char* name) {
    free(g->scene.heroName);
    g->scene.heroName = name ? dup_text(name) : dup_text("Unknown");
}

void game_set_dialog(GameState* g, const char* text) {
    if (g->scene.dialog) {
        for (int i = 0; i < g->scene.dialogCount; i++) free(g->scene.dialog[i]);
        free(g->scene.dialog);
    }
    g->scene.dialog = malloc(sizeof(char*));
    g->scene.dialog[0] = text ? dup_text(text) : dup_text("");
    g->scene.dialogCount = 1;
    g->dialogIndex = 0;
    reset_text(g);
}

void game_set_background(GameState* g, const char* path) {
    free(g->scene.imagePath);
    g->scene.imagePath = path ? dup_text(path) : NULL;
    load_background(g);
}

void game_set_music(GameState* g, const char* path) {
    free(g->scene.musicPath);
    g->scene.musicPath = path ? dup_text(path) : NULL;
    load_music(g);
}

void game_clear_choices(GameState* g) {
    scene_clear_choices(&g->scene);
    g->selectedChoice = 0;
}

void game_add_choice(GameState* g, const char* text, int nextId, const char* scriptPath) {
    scene_add_choice(&g->scene, text, nextId, scriptPath);
}

void game_start_topdown(GameState* g, const char* mapPath, int exitSceneId) {
    if (g->inMiniGame) lua_minigame_stop(&gLua, g);
    char* resolved = resolve_asset_path(g, mapPath);
    if (topdown_load_map(g, resolved)) {
        g->topdownExitScene = exitSceneId;
        g->topdownTileSize = 32;
        g->inTopdown = true;
        g->topdownLastX = g->topdownPlayerX;
        g->topdownLastY = g->topdownPlayerY;
    }
    else {
        TraceLog(LOG_WARNING, "Topdown map not found: %s", resolved ? resolved : "(null)");
        snprintf(g->statusMessage, sizeof(g->statusMessage), "Map not found: %s", resolved ? resolved : "(null)");
        g->statusTimer = 2.5f;
    }
    if (resolved) free(resolved);
}

void game_stop_topdown(GameState* g) {
    g->inTopdown = false;
    topdown_clear(g);
    lua_topdown_clear_handler(&gLua, g);
}

static void apply_choice(GameState* g, int index) {
    if (index < 0 || index >= g->scene.choiceCount) return;
    Choice* choice = &g->scene.choices[index];
    int nextId = choice->nextSceneId;
    char* scriptPath = NULL;
    if (choice->scriptPath) scriptPath = dup_text(choice->scriptPath);
    if (scriptPath && FileExists(scriptPath)) {
        lua_run_script(&gLua, g, scriptPath);
    }
    if (scriptPath) free(scriptPath);
    if (g->pendingSceneId >= 0) {
        int next = g->pendingSceneId;
        g->pendingSceneId = -1;
        load_scene(g, next);
        return;
    }
    if (nextId >= 0) load_scene(g, nextId);
}

static void save_to_slot(GameState* g, int slot) {
    char dir[256];
    if (g->assetRoot[0] != '\0') snprintf(dir, sizeof(dir), "%s/saves", g->assetRoot);
    else snprintf(dir, sizeof(dir), "assets/saves");
    if (!DirectoryExists(dir)) MakeDirectory(dir);
    char path[256];
    snprintf(path, sizeof(path), "%s/slot%d.json", dir, slot);

    SaveData data;
    save_data_init(&data);
    data.sceneId = g->sceneId;
    data.dialogIndex = g->dialogIndex;
    data.dialogChar = g->shownChars;
    data.selectedChoice = g->selectedChoice;
    data.musicVolume = g->settings.musicVolume;
    data.textSpeed = g->settings.textSpeed;
    data.fullscreen = g->settings.fullscreen;
    flags_copy(&data.flags, &g->flags);

    if (save_game_to_file(path, &data)) {
        snprintf(g->statusMessage, sizeof(g->statusMessage), "Saved to %s", path);
    }
    else {
        snprintf(g->statusMessage, sizeof(g->statusMessage), "Failed to save %s", path);
    }
    g->statusTimer = 2.5f;
    save_data_free(&data);
}

static void load_from_slot(GameState* g, int slot) {
    char path[256];
    if (g->assetRoot[0] != '\0') snprintf(path, sizeof(path), "%s/saves/slot%d.json", g->assetRoot, slot);
    else snprintf(path, sizeof(path), "assets/saves/slot%d.json", slot);

    SaveData data;
    save_data_init(&data);
    char err[256] = {0};
    if (!load_game_from_file(path, &data, err, sizeof(err))) {
        snprintf(g->statusMessage, sizeof(g->statusMessage), "%s", err[0] ? err : "Failed to load");
        g->statusTimer = 2.5f;
        save_data_free(&data);
        return;
    }

    g->settings.musicVolume = (float)data.musicVolume;
    g->settings.textSpeed = (float)data.textSpeed;
    if (data.fullscreen != g->settings.fullscreen) {
        g->settings.fullscreen = data.fullscreen;
        ToggleFullscreen();
    }

    flags_clear(&g->flags);
    flags_copy(&g->flags, &data.flags);
    load_scene(g, data.sceneId);
    g->dialogIndex = data.dialogIndex;
    if (g->dialogIndex < 0) g->dialogIndex = 0;
    if (g->dialogIndex >= g->scene.dialogCount) g->dialogIndex = g->scene.dialogCount - 1;
    g->selectedChoice = data.selectedChoice;
    if (g->scene.choiceCount <= 0) {
        g->selectedChoice = 0;
    }
    else {
        if (g->selectedChoice < 0) g->selectedChoice = 0;
        if (g->selectedChoice >= g->scene.choiceCount) g->selectedChoice = g->scene.choiceCount - 1;
    }
    g->shownChars = data.dialogChar;
    g->shownFloat = (float)data.dialogChar;
    g->textAnimating = false;

    snprintf(g->statusMessage, sizeof(g->statusMessage), "Loaded %s", path);
    g->statusTimer = 2.5f;
    save_data_free(&data);
}

void game_init(GameState* g) {
    memset(g, 0, sizeof(*g));
    g->showInterface = true;
    g->autoMode = false;
    g->autoTimer = 0.0f;
    g->uiMode = UI_MODE_SCENE;
    g->menuIndex = 0;
    g->settingsIndex = 0;
    g->saveSlot = 0;
    g->settings.musicVolume = 0.8f;
    g->settings.textSpeed = 60.0f;
    g->settings.fullscreen = false;
    g->windowedW = 1280;
    g->windowedH = 720;
    g->windowedX = 0;
    g->windowedY = 0;
    g->lastW = 1280;
    g->lastH = 720;
    g->inMiniGame = false;
    g->miniUpdateRef = -1;
    g->miniDrawRef = -1;
    g->inTopdown = false;
    g->topdownExitScene = -1;
    g->topdownMapW = 0;
    g->topdownMapH = 0;
    g->topdownTileSize = 32;
    g->topdownPlayerX = 0;
    g->topdownPlayerY = 0;
    g->topdownLastX = 0;
    g->topdownLastY = 0;
    g->topdownTriggerRef = -1;
    g->topdownMap = NULL;
    g->pendingSceneId = -1;
    g->running = true;

    flags_init(&g->flags);
    scene_init(&g->scene);

    pick_asset_root(g);

    char* panelPath = resolve_asset_path(g, "fonts/IBMPlexMono.ttf");
    char* menuPath = resolve_asset_path(g, "fonts/RobotoMono-Bold.ttf");
    if (panelPath && !FileExists(panelPath)) {
        free(panelPath);
        panelPath = find_any_font(g);
    }
    if (menuPath && !FileExists(menuPath)) {
        free(menuPath);
        menuPath = find_any_font(g);
    }
    g->panelFont = LoadCyrillicFont(panelPath ? panelPath : textPanelFont, fontLoadSize);
    g->menuFont = LoadCyrillicFont(menuPath ? menuPath : textMenuFont, fontLoadSize);
    if (panelPath) free(panelPath);
    if (menuPath) free(menuPath);
    if (g->panelFont.texture.id == 0) {
        TraceLog(LOG_WARNING, "Panel font failed to load. Cyrillic may not render.");
        g->panelFont = GetFontDefault();
    }
    if (g->menuFont.texture.id == 0) {
        TraceLog(LOG_WARNING, "Menu font failed to load. Cyrillic may not render.");
        g->menuFont = GetFontDefault();
    }

    update_screen(g);
    g->windowedW = g->screen.sw;
    g->windowedH = g->screen.sh;
    Vector2 winPos = GetWindowPosition();
    g->windowedX = (int)winPos.x;
    g->windowedY = (int)winPos.y;
    g->lastW = g->screen.sw;
    g->lastH = g->screen.sh;
    resolution_control(g);

    lua_context_init(&gLua, g);
    load_scene(g, 0);
}

void game_update(GameState* g) {
    update_screen(g);
    resolution_control(g);

    float dt = GetFrameTime();
    if (g->inTopdown && g->uiMode == UI_MODE_SCENE) {
        topdown_update(g);
    }
    else if (g->inMiniGame && g->uiMode == UI_MODE_SCENE) {
        if (!lua_call_minigame_update(&gLua, g, dt)) {
            lua_minigame_stop(&gLua, g);
        }
    }
    else {
        ui_update(g, dt);
    }

    if (g->pendingSceneId >= 0) {
        int next = g->pendingSceneId;
        g->pendingSceneId = -1;
        load_scene(g, next);
    }

    if (g->musicLoaded) {
        SetMusicVolume(g->music, g->settings.musicVolume);
        UpdateMusicStream(g->music);
    }

    if (g->statusTimer > 0.0f) {
        g->statusTimer -= dt;
        if (g->statusTimer < 0.0f) g->statusTimer = 0.0f;
    }
}

void game_draw(GameState* g) {
    BeginDrawing();
    ClearBackground(BLACK);

    if (g->backgroundLoaded) {
        Rectangle src = {0, 0, (float)g->background.width, (float)g->background.height};
        Rectangle dst = {0, 0, (float)g->screen.sw, (float)g->screen.sh};
        DrawTexturePro(g->background, src, dst, (Vector2){0, 0}, 0.0f, WHITE);
    }

    if (g->inTopdown && g->uiMode == UI_MODE_SCENE) {
        topdown_draw(g);
    }
    else if (g->inMiniGame && g->uiMode == UI_MODE_SCENE) {
        lua_call_minigame_draw(&gLua, g);
    }
    else {
        ui_draw(g);
    }

    EndDrawing();
}

void game_shutdown(GameState* g) {
    unload_music(g);
    unload_background(g);
    scene_free(&g->scene);
    flags_free(&g->flags);
    lua_minigame_stop(&gLua, g);
    game_stop_topdown(g);
    UnloadFont(g->panelFont);
    UnloadFont(g->menuFont);
    lua_context_close(&gLua);
}

void ui_menu_action(GameState* g, int action) {
    if (action == 0) g->uiMode = UI_MODE_SCENE;
    else if (action == 1) save_to_slot(g, g->saveSlot);
    else if (action == 2) load_from_slot(g, g->saveSlot);
    else if (action == 3) g->uiMode = UI_MODE_SETTINGS;
    else if (action == 4) g->running = false;
}

void ui_settings_action(GameState* g, int action, int dir) {
    if (action == 0) {
        g->settings.musicVolume += dir * 0.05f;
        if (g->settings.musicVolume < 0.0f) g->settings.musicVolume = 0.0f;
        if (g->settings.musicVolume > 1.0f) g->settings.musicVolume = 1.0f;
    }
    else if (action == 1) {
        g->settings.textSpeed += dir * 5.0f;
        if (g->settings.textSpeed < 5.0f) g->settings.textSpeed = 5.0f;
        if (g->settings.textSpeed > 240.0f) g->settings.textSpeed = 240.0f;
    }
    else if (action == 2) {
        if (!g->settings.fullscreen) {
            g->windowedW = GetScreenWidth();
            g->windowedH = GetScreenHeight();
            Vector2 winPos = GetWindowPosition();
            g->windowedX = (int)winPos.x;
            g->windowedY = (int)winPos.y;
            int monitor = GetCurrentMonitor();
            int mw = GetMonitorWidth(monitor);
            int mh = GetMonitorHeight(monitor);
#if defined(__APPLE__)
            SetWindowState(FLAG_WINDOW_UNDECORATED);
            SetWindowPosition(0, 0);
            SetWindowSize(mw, mh);
            update_screen(g);
            g->lastW = g->screen.sw;
            g->lastH = g->screen.sh;
            g->settings.fullscreen = true;
#else
            ToggleFullscreen();
            SetWindowSize(mw, mh);
            update_screen(g);
            g->lastW = g->screen.sw;
            g->lastH = g->screen.sh;
            g->settings.fullscreen = true;
#endif
        }
        else {
#if defined(__APPLE__)
            ClearWindowState(FLAG_WINDOW_UNDECORATED);
            SetWindowSize(g->windowedW > 0 ? g->windowedW : 1280, g->windowedH > 0 ? g->windowedH : 720);
            SetWindowPosition(g->windowedX, g->windowedY);
            update_screen(g);
            g->lastW = g->screen.sw;
            g->lastH = g->screen.sh;
            g->settings.fullscreen = false;
#else
            ToggleFullscreen();
            SetWindowSize(g->windowedW > 0 ? g->windowedW : 1280, g->windowedH > 0 ? g->windowedH : 720);
            update_screen(g);
            g->lastW = g->screen.sw;
            g->lastH = g->screen.sh;
            g->settings.fullscreen = false;
#endif
        }
    }
    else if (action == 3) {
        g->uiMode = UI_MODE_MENU;
    }
}

void game_scene_select_choice(GameState* g, int index) {
    apply_choice(g, index);
}

void game_save_slot(GameState* g, int slot) {
    save_to_slot(g, slot);
}

void game_load_slot(GameState* g, int slot) {
    load_from_slot(g, slot);
}
