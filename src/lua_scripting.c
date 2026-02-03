#include "lua_scripting.h"
#include "game.h"
#include "scene.h"
#include "flags.h"
#include "raylib.h"
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <string.h>

static GameState* lua_get_game(lua_State* L) {
    lua_getfield(L, LUA_REGISTRYINDEX, "game_state");
    GameState* g = (GameState*)lua_touserdata(L, -1);
    lua_pop(L, 1);
    return g;
}

static void minigame_unref(lua_State* L, int* ref) {
    if (*ref >= 0) {
        luaL_unref(L, LUA_REGISTRYINDEX, *ref);
        *ref = -1;
    }
}

static int l_topdown_set_handler(lua_State* L) {
    GameState* g = lua_get_game(L);
    minigame_unref(L, &g->topdownTriggerRef);

    if (lua_gettop(L) >= 1 && !lua_isnil(L, 1)) {
        if (lua_isfunction(L, 1)) {
            lua_pushvalue(L, 1);
            g->topdownTriggerRef = luaL_ref(L, LUA_REGISTRYINDEX);
        }
        else if (lua_isstring(L, 1)) {
            lua_getglobal(L, lua_tostring(L, 1));
            if (lua_isfunction(L, -1)) g->topdownTriggerRef = luaL_ref(L, LUA_REGISTRYINDEX);
            else lua_pop(L, 1);
        }
    }
    return 0;
}

static int l_topdown_clear_handler(lua_State* L) {
    GameState* g = lua_get_game(L);
    minigame_unref(L, &g->topdownTriggerRef);
    return 0;
}

static int l_set_flag(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* key = luaL_checkstring(L, 1);
    double value = luaL_checknumber(L, 2);
    flags_set(&g->flags, key, value);
    return 0;
}

static int l_get_flag(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* key = luaL_checkstring(L, 1);
    double value = 0.0;
    if (flags_get(&g->flags, key, &value)) {
        lua_pushnumber(L, value);
        return 1;
    }
    lua_pushnil(L);
    return 1;
}

static int l_goto_scene(lua_State* L) {
    GameState* g = lua_get_game(L);
    int id = (int)luaL_checkinteger(L, 1);
    game_request_scene(g, id);
    return 0;
}

static int l_set_hero(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* name = luaL_checkstring(L, 1);
    game_set_hero(g, name);
    return 0;
}

static int l_set_dialog(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* text = luaL_checkstring(L, 1);
    game_set_dialog(g, text);
    return 0;
}

static int l_set_background(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* path = luaL_checkstring(L, 1);
    game_set_background(g, path);
    return 0;
}

static int l_set_music(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* path = luaL_checkstring(L, 1);
    game_set_music(g, path);
    return 0;
}

static int l_clear_choices(lua_State* L) {
    GameState* g = lua_get_game(L);
    game_clear_choices(g);
    return 0;
}

static int l_add_choice(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* text = luaL_checkstring(L, 1);
    int nextId = (int)luaL_optinteger(L, 2, -1);
    const char* script = luaL_optstring(L, 3, NULL);
    game_add_choice(g, text, nextId, script);
    return 0;
}

static int l_start_minigame(lua_State* L) {
    GameState* g = lua_get_game(L);
    int updateRef = -1;
    int drawRef = -1;

    if (lua_gettop(L) >= 1 && !lua_isnil(L, 1)) {
        if (lua_isfunction(L, 1)) {
            lua_pushvalue(L, 1);
            updateRef = luaL_ref(L, LUA_REGISTRYINDEX);
        }
        else if (lua_isstring(L, 1)) {
            lua_getglobal(L, lua_tostring(L, 1));
            if (lua_isfunction(L, -1)) updateRef = luaL_ref(L, LUA_REGISTRYINDEX);
            else lua_pop(L, 1);
        }
    }
    if (lua_gettop(L) >= 2 && !lua_isnil(L, 2)) {
        if (lua_isfunction(L, 2)) {
            lua_pushvalue(L, 2);
            drawRef = luaL_ref(L, LUA_REGISTRYINDEX);
        }
        else if (lua_isstring(L, 2)) {
            lua_getglobal(L, lua_tostring(L, 2));
            if (lua_isfunction(L, -1)) drawRef = luaL_ref(L, LUA_REGISTRYINDEX);
            else lua_pop(L, 1);
        }
    }

    if (updateRef < 0 && drawRef < 0) return 0;

    minigame_unref(L, &g->miniUpdateRef);
    minigame_unref(L, &g->miniDrawRef);
    g->miniUpdateRef = updateRef;
    g->miniDrawRef = drawRef;
    g->inMiniGame = true;
    return 0;
}

static int l_stop_minigame(lua_State* L) {
    GameState* g = lua_get_game(L);
    g->inMiniGame = false;
    minigame_unref(L, &g->miniUpdateRef);
    minigame_unref(L, &g->miniDrawRef);
    return 0;
}

static int l_is_minigame(lua_State* L) {
    GameState* g = lua_get_game(L);
    lua_pushboolean(L, g->inMiniGame);
    return 1;
}

static int l_start_topdown(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* mapPath = luaL_checkstring(L, 1);
    int exitScene = (int)luaL_optinteger(L, 2, -1);
    game_start_topdown(g, mapPath, exitScene);
    return 0;
}

static int l_stop_topdown(lua_State* L) {
    GameState* g = lua_get_game(L);
    game_stop_topdown(g);
    return 0;
}

static int l_draw_text(lua_State* L) {
    GameState* g = lua_get_game(L);
    const char* text = luaL_checkstring(L, 1);
    float x = (float)luaL_checknumber(L, 2);
    float y = (float)luaL_checknumber(L, 3);
    float size = (float)luaL_optnumber(L, 4, 24.0);
    int r = (int)luaL_optinteger(L, 5, 255);
    int gcol = (int)luaL_optinteger(L, 6, 255);
    int b = (int)luaL_optinteger(L, 7, 255);
    int a = (int)luaL_optinteger(L, 8, 255);
    DrawTextEx(g->menuFont, text, (Vector2){x, y}, size, 1.0f, (Color){r, gcol, b, a});
    return 0;
}

static int l_draw_rect(lua_State* L) {
    float x = (float)luaL_checknumber(L, 1);
    float y = (float)luaL_checknumber(L, 2);
    float w = (float)luaL_checknumber(L, 3);
    float h = (float)luaL_checknumber(L, 4);
    int r = (int)luaL_optinteger(L, 5, 255);
    int gcol = (int)luaL_optinteger(L, 6, 255);
    int b = (int)luaL_optinteger(L, 7, 255);
    int a = (int)luaL_optinteger(L, 8, 255);
    DrawRectangle((int)x, (int)y, (int)w, (int)h, (Color){r, gcol, b, a});
    return 0;
}

static int l_get_mouse(lua_State* L) {
    Vector2 pos = GetMousePosition();
    lua_pushnumber(L, pos.x);
    lua_pushnumber(L, pos.y);
    return 2;
}

static int l_is_mouse_pressed(lua_State* L) {
    int btn = (int)luaL_checkinteger(L, 1);
    lua_pushboolean(L, IsMouseButtonPressed(btn));
    return 1;
}

static int l_is_key_pressed(lua_State* L) {
    int key = (int)luaL_checkinteger(L, 1);
    lua_pushboolean(L, IsKeyPressed(key));
    return 1;
}

static int l_get_screen(lua_State* L) {
    GameState* g = lua_get_game(L);
    lua_pushinteger(L, g->screen.sw);
    lua_pushinteger(L, g->screen.sh);
    return 2;
}

static int l_log(lua_State* L) {
    const char* msg = luaL_checkstring(L, 1);
    TraceLog(LOG_INFO, "[Lua] %s", msg);
    return 0;
}

static void register_api(lua_State* L) {
    lua_newtable(L);
    lua_pushcfunction(L, l_set_flag);
    lua_setfield(L, -2, "set_flag");
    lua_pushcfunction(L, l_get_flag);
    lua_setfield(L, -2, "get_flag");
    lua_pushcfunction(L, l_goto_scene);
    lua_setfield(L, -2, "goto_scene");
    lua_pushcfunction(L, l_set_hero);
    lua_setfield(L, -2, "set_hero");
    lua_pushcfunction(L, l_set_dialog);
    lua_setfield(L, -2, "set_dialog");
    lua_pushcfunction(L, l_set_background);
    lua_setfield(L, -2, "set_background");
    lua_pushcfunction(L, l_set_music);
    lua_setfield(L, -2, "set_music");
    lua_pushcfunction(L, l_clear_choices);
    lua_setfield(L, -2, "clear_choices");
    lua_pushcfunction(L, l_add_choice);
    lua_setfield(L, -2, "add_choice");
    lua_pushcfunction(L, l_log);
    lua_setfield(L, -2, "log");
    lua_pushcfunction(L, l_start_minigame);
    lua_setfield(L, -2, "start_minigame");
    lua_pushcfunction(L, l_stop_minigame);
    lua_setfield(L, -2, "stop_minigame");
    lua_pushcfunction(L, l_is_minigame);
    lua_setfield(L, -2, "is_minigame");
    lua_pushcfunction(L, l_topdown_set_handler);
    lua_setfield(L, -2, "topdown_set_handler");
    lua_pushcfunction(L, l_topdown_clear_handler);
    lua_setfield(L, -2, "topdown_clear_handler");
    lua_pushcfunction(L, l_start_topdown);
    lua_setfield(L, -2, "start_topdown");
    lua_pushcfunction(L, l_stop_topdown);
    lua_setfield(L, -2, "stop_topdown");
    lua_pushcfunction(L, l_draw_text);
    lua_setfield(L, -2, "draw_text");
    lua_pushcfunction(L, l_draw_rect);
    lua_setfield(L, -2, "draw_rect");
    lua_pushcfunction(L, l_get_mouse);
    lua_setfield(L, -2, "get_mouse");
    lua_pushcfunction(L, l_is_mouse_pressed);
    lua_setfield(L, -2, "is_mouse_pressed");
    lua_pushcfunction(L, l_is_key_pressed);
    lua_setfield(L, -2, "is_key_pressed");
    lua_pushcfunction(L, l_get_screen);
    lua_setfield(L, -2, "get_screen");
    lua_setglobal(L, "engine");
}

bool lua_context_init(LuaContext* ctx, struct GameState* game) {
    ctx->L = luaL_newstate();
    if (!ctx->L) return false;
    luaL_openlibs(ctx->L);
    lua_pushlightuserdata(ctx->L, game);
    lua_setfield(ctx->L, LUA_REGISTRYINDEX, "game_state");
    register_api(ctx->L);
    return true;
}

void lua_context_close(LuaContext* ctx) {
    if (ctx->L) lua_close(ctx->L);
    ctx->L = NULL;
}

bool lua_run_script(LuaContext* ctx, struct GameState* game, const char* path) {
    if (!ctx->L || !path || !*path) return false;
    lua_pushlightuserdata(ctx->L, game);
    lua_setfield(ctx->L, LUA_REGISTRYINDEX, "game_state");
    int status = luaL_dofile(ctx->L, path);
    if (status != LUA_OK) {
        const char* err = lua_tostring(ctx->L, -1);
        TraceLog(LOG_WARNING, "Lua error: %s", err ? err : "unknown");
        lua_pop(ctx->L, 1);
        return false;
    }
    return true;
}

bool lua_call_minigame_update(LuaContext* ctx, struct GameState* game, float dt) {
    if (!ctx->L || game->miniUpdateRef < 0) return true;
    lua_rawgeti(ctx->L, LUA_REGISTRYINDEX, game->miniUpdateRef);
    lua_pushnumber(ctx->L, dt);
    if (lua_pcall(ctx->L, 1, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(ctx->L, -1);
        TraceLog(LOG_WARNING, "Lua minigame update error: %s", err ? err : "unknown");
        lua_pop(ctx->L, 1);
        return false;
    }
    return true;
}

bool lua_call_minigame_draw(LuaContext* ctx, struct GameState* game) {
    if (!ctx->L || game->miniDrawRef < 0) return true;
    lua_rawgeti(ctx->L, LUA_REGISTRYINDEX, game->miniDrawRef);
    if (lua_pcall(ctx->L, 0, 0, 0) != LUA_OK) {
        const char* err = lua_tostring(ctx->L, -1);
        TraceLog(LOG_WARNING, "Lua minigame draw error: %s", err ? err : "unknown");
        lua_pop(ctx->L, 1);
        return false;
    }
    return true;
}

void lua_minigame_stop(LuaContext* ctx, struct GameState* game) {
    if (!ctx->L) return;
    game->inMiniGame = false;
    minigame_unref(ctx->L, &game->miniUpdateRef);
    minigame_unref(ctx->L, &game->miniDrawRef);
}

bool lua_call_topdown_trigger(LuaContext* ctx, struct GameState* game, char id, int x, int y, bool* handled) {
    if (handled) *handled = false;
    if (!ctx->L) return false;

    bool hasHandler = false;
    if (game->topdownTriggerRef >= 0) {
        lua_rawgeti(ctx->L, LUA_REGISTRYINDEX, game->topdownTriggerRef);
        hasHandler = lua_isfunction(ctx->L, -1);
    }
    else {
        lua_getglobal(ctx->L, "topdown_trigger");
        hasHandler = lua_isfunction(ctx->L, -1);
    }
    if (!hasHandler) {
        lua_pop(ctx->L, 1);
        return true;
    }

    char idStr[2] = { id, '\0' };
    lua_pushstring(ctx->L, idStr);
    lua_pushinteger(ctx->L, x);
    lua_pushinteger(ctx->L, y);
    if (lua_pcall(ctx->L, 3, 1, 0) != LUA_OK) {
        const char* err = lua_tostring(ctx->L, -1);
        TraceLog(LOG_WARNING, "Lua topdown trigger error: %s", err ? err : "unknown");
        lua_pop(ctx->L, 1);
        return false;
    }
    if (handled && lua_isboolean(ctx->L, -1)) *handled = lua_toboolean(ctx->L, -1);
    lua_pop(ctx->L, 1);
    return true;
}

void lua_topdown_clear_handler(LuaContext* ctx, struct GameState* game) {
    if (!ctx->L) return;
    minigame_unref(ctx->L, &game->topdownTriggerRef);
}
