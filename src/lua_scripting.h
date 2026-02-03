#pragma once
#include <stdbool.h>

struct GameState;

typedef struct {
    struct lua_State* L;
} LuaContext;

bool lua_context_init(LuaContext* ctx, struct GameState* game);
void lua_context_close(LuaContext* ctx);
bool lua_run_script(LuaContext* ctx, struct GameState* game, const char* path);
bool lua_call_minigame_update(LuaContext* ctx, struct GameState* game, float dt);
bool lua_call_minigame_draw(LuaContext* ctx, struct GameState* game);
void lua_minigame_stop(LuaContext* ctx, struct GameState* game);
bool lua_call_topdown_trigger(LuaContext* ctx, struct GameState* game, char id, int x, int y, bool* handled);
void lua_topdown_clear_handler(LuaContext* ctx, struct GameState* game);
