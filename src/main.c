#include <stdio.h>
#include <limits.h>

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

    if (lua_pcall(L, 4, 5, 0) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_settop(L, base);
        return false;
    }

    if (!lua_isnumber(L, -5) ||
        !lua_isnumber(L, -4) ||
        !lua_isinteger(L, -3) ||
        !lua_istable(L, -2) ||
        !lua_istable(L, -1)) {
        lua_settop(L, base);
        return false;
    }

    state->x = (float)lua_tonumber(L, -5);
    state->y = (float)lua_tonumber(L, -4);
    state->score = (int)lua_tointeger(L, -3);

    int stars_index = lua_absindex(L, -2);
    int platforms_index = lua_absindex(L, -1);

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
