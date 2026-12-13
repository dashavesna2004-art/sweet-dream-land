#include <stdio.h>
#include <limits.h>
#include <string.h>

#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

#include "core.h"
#include "game_script.h"

static lua_State *L = NULL;

bool core_init(void)
{
    printf("Sweet Dream Land\n");
    printf("Pointer width: %zu bits\n",
           sizeof(void *) * CHAR_BIT);

    L = luaL_newstate();

    if (L == NULL)
        return false;

    luaL_openlibs(L);

    if (luaL_loadbuffer(L,
        (const char *)game_script,
        sizeof(game_script),
        "game.lua") != LUA_OK ||
        lua_pcall(L, 0, 0, 0) != LUA_OK) {

        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        core_shutdown();
        return false;
    }

    printf("Lua version: %s\n", LUA_VERSION);

    return true;
}

bool core_update(double dt,
                 bool left,
                 bool right,
                 bool jump,
                 GameState *state)
{
    if (L == NULL || state == NULL)
        return false;

    int base = lua_gettop(L);

    lua_getglobal(L, "game_update");

    lua_pushnumber(L, dt);
    lua_pushboolean(L, left);
    lua_pushboolean(L, right);
    lua_pushboolean(L, jump);

    if (lua_pcall(L, 4, 9, 0) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_settop(L, base);
        return false;
    }

    if (!lua_isnumber(L, -9) ||
        !lua_isnumber(L, -8) ||
        !lua_isinteger(L, -7) ||
        !lua_istable(L, -6) ||
        !lua_istable(L, -5) ||
        !lua_istable(L, -4) ||
        !lua_isinteger(L, -3) ||
        !lua_isnumber(L, -2) ||
        lua_type(L, -1) != LUA_TSTRING) {
        lua_settop(L, base);
        return false;
    }

    state->x = (float)lua_tonumber(L, -9);
    state->y = (float)lua_tonumber(L, -8);
    state->score = (int)lua_tointeger(L, -7);

    int stars_index = lua_absindex(L, -6);
    int platforms_index = lua_absindex(L, -5);
    int enemies_index = lua_absindex(L, -4);

    state->lives = (int)lua_tointeger(L, -3);
    state->invincible = (float)lua_tonumber(L, -2);

    const char *status = lua_tostring(L, -1);

    if (strcmp(status, "won") == 0)
        state->status = GAME_WON;
    else if (strcmp(status, "lost") == 0)
        state->status = GAME_LOST;
    else if (strcmp(status, "playing") == 0)
        state->status = GAME_PLAYING;
    else {
        lua_settop(L, base);
        return false;
    }

    size_t count = lua_rawlen(L, stars_index);

    if (count > MAX_STARS) {
        lua_settop(L, base);
        return false;
    }

    state->star_count = (int)count;

    for (int i = 0; i < state->star_count; i++) {

        lua_rawgeti(L, stars_index, i + 1);

        if (!lua_istable(L, -1)) {
            lua_settop(L, base);
            return false;
        }

        lua_getfield(L, -1, "x");
        state->stars[i].x =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_getfield(L, -1, "y");
        state->stars[i].y =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_getfield(L, -1, "collected");
        state->stars[i].collected =
            lua_toboolean(L, -1);
        lua_pop(L, 1);

        lua_pop(L, 1);
    }

    size_t platform_count = lua_rawlen(L, platforms_index);

    if (platform_count > MAX_PLATFORMS) {
        lua_settop(L, base);
        return false;
    }

    state->platform_count = (int)platform_count;

    for (int i = 0; i < state->platform_count; i++) {

        lua_rawgeti(L, platforms_index, i + 1);

        if (!lua_istable(L, -1)) {
            lua_settop(L, base);
            return false;
        }

        lua_getfield(L, -1, "x");
        state->platforms[i].x =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_getfield(L, -1, "y");
        state->platforms[i].y =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_getfield(L, -1, "w");
        state->platforms[i].w =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_getfield(L, -1, "h");
        state->platforms[i].h =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_pop(L, 1);
    }

    size_t enemy_count = lua_rawlen(L, enemies_index);

    if (enemy_count > MAX_ENEMIES) {
        lua_settop(L, base);
        return false;
    }

    state->enemy_count = (int)enemy_count;

    for (int i = 0; i < state->enemy_count; i++) {

        lua_rawgeti(L, enemies_index, i + 1);

        if (!lua_istable(L, -1)) {
            lua_settop(L, base);
            return false;
        }

        lua_getfield(L, -1, "x");
        state->enemies[i].x =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_getfield(L, -1, "y");
        state->enemies[i].y =
            (float)lua_tonumber(L, -1);
        lua_pop(L, 1);

        lua_pop(L, 1);
    }

    lua_settop(L, base);

    return true;
}

bool core_reset(void)
{
    if (L == NULL)
        return false;

    int base = lua_gettop(L);

    lua_getglobal(L, "game_reset");

    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_settop(L, base);
        return false;
    }

    lua_settop(L, base);
    return true;
}

void core_shutdown(void)
{
    if (L != NULL) {
        lua_close(L);
        L = NULL;
    }
}
