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
                 float *x,
                 float *y)
{
    lua_getglobal(L, "game_update");

    lua_pushnumber(L, dt);
    lua_pushboolean(L, left);
    lua_pushboolean(L, right);
    lua_pushboolean(L, jump);

    if (lua_pcall(L, 4, 2, 0) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_pop(L, 1);
        return false;
    }

    if (!lua_isnumber(L, -2) ||
        !lua_isnumber(L, -1)) {
        lua_pop(L, 2);
        return false;
    }

    *x = (float)lua_tonumber(L, -2);
    *y = (float)lua_tonumber(L, -1);

    lua_pop(L, 2);

    return true;
}

void core_shutdown(void)
{
    if (L != NULL) {
        lua_close(L);
        L = NULL;
    }
}
