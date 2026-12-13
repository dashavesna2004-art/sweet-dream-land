#include <stdio.h>
#include <limits.h>
#include <stdint.h>

#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
#include "game_script.h"

int core_check(void)
{
    printf("Sweet Dream Land\n");
    printf("Pointer width: %zu bits\n",
           sizeof(void *) * CHAR_BIT);

    lua_State *L = luaL_newstate();

    if (L == NULL) {
        fprintf(stderr, "Lua initialization failed\n");
        return 1;
    }

    luaL_openlibs(L);

    if (luaL_loadbuffer(L, (const char *)game_script,
        sizeof(game_script), "game.lua") != LUA_OK ||
        lua_pcall(L, 0, 0, 0) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    lua_getglobal(L, "calculate_score");
    lua_pushinteger(L, 3);

    if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    printf("Lua version: %s\n", LUA_VERSION);
    printf("Stars: 3\n");
    printf("Score: %d\n", (int)lua_tointeger(L, -1));

    lua_pop(L, 1);
    lua_close(L);

    return 0;
}

