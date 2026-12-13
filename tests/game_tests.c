#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "core.h"
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAILED at line %d: %s\n", \
                __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int unit_tests(const char *script)
{
    lua_State *L = luaL_newstate();
    CHECK(L != NULL);

    luaL_openlibs(L);

    if (luaL_dofile(L, script) != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    for (int i = 0; i <= 16; ++i) {
        lua_getglobal(L, "calculate_score");
        lua_pushinteger(L, i);

        CHECK(lua_pcall(L, 1, 1, 0) == LUA_OK);
        CHECK(lua_isinteger(L, -1));
        CHECK(lua_tointeger(L, -1) == i * 10);

        lua_pop(L, 1);
    }

    lua_close(L);

    printf("PASS: score calculation (17 cases)\n");
    return 0;
}

static int integration_tests(void)
{
    GameState s = {0};

    CHECK(core_init());
    CHECK(core_update(0, false, false, false, &s));

    CHECK(s.x == 80);
    CHECK(s.y == 360);
    CHECK(s.score == 0);
    CHECK(s.lives == 3);
    CHECK(s.star_count == 6);
    CHECK(s.platform_count == 3);
    CHECK(s.enemy_count == 2);
    CHECK(s.status == GAME_PLAYING);

    printf("PASS: initial game state\n");

    for (int i = 0; i < 6; ++i)
        CHECK(core_update(0.05, false, true, false, &s));

    CHECK(s.x > 80);
    CHECK(s.score == 10);
    CHECK(s.stars[0].collected);

    printf("PASS: movement and star collection\n");

    CHECK(core_update(0.05, false, false, true, &s));
    CHECK(s.y < 360);

    printf("PASS: jumping\n");

    CHECK(core_reset());
    CHECK(core_update(0, false, false, false, &s));

    CHECK(s.x == 80);
    CHECK(s.score == 0);
    CHECK(s.lives == 3);

    for (int i = 0; i < s.star_count; ++i)
        CHECK(!s.stars[i].collected);

    printf("PASS: game reset\n");

    for (int i = 0; i < 30; ++i)
        CHECK(core_update(0.05, true, false, false, &s));

    CHECK(s.x == 0);

    printf("PASS: world boundary\n");

    CHECK(core_reset());

    for (int i = 0; i < 24; ++i)
        CHECK(core_update(0.05, false, true, false, &s));

    for (int i = 0; i < 600 &&
         s.status == GAME_PLAYING; ++i)
        CHECK(core_update(0.05, false, false, false, &s));

    CHECK(s.lives == 0);
    CHECK(s.status == GAME_LOST);

    printf("PASS: enemy damage and game over\n");

    CHECK(core_reset());
    CHECK(core_update(0, false, false, false, &s));

    CHECK(s.status == GAME_PLAYING);
    CHECK(s.lives == 3);

    core_shutdown();

    printf("PASS: restart after game over\n");
    return 0;
}

static uint32_t random_state = 123456789u;

static uint32_t next_random(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 17;
    random_state ^= random_state << 5;
    return random_state;
}

static int property_tests(void)
{
    GameState s = {0};

    CHECK(core_init());

    for (int trial = 0; trial < 32; ++trial) {

        CHECK(core_reset());

        int previous_score = 0;
        int previous_lives = 3;

        for (int step = 0; step < 400; ++step) {

            uint32_t r = next_random();

            bool left = (r & 1u) != 0;
            bool right = (r & 2u) != 0;
            bool jump = (r & 4u) != 0;

            double dt =
                ((double)(next_random() % 101) - 10.0)
                / 1000.0;

            CHECK(core_update(dt, left, right, jump, &s));

            CHECK(s.x >= 0 && s.x <= 760);
            CHECK(s.y >= 0 && s.y <= 360);

            CHECK(s.lives >= 0 && s.lives <= 3);
            CHECK(s.lives <= previous_lives);

            CHECK(s.score >= 0 && s.score <= 60);
            CHECK(s.score >= previous_score);
            CHECK(s.score % 10 == 0);

            CHECK(s.star_count == 6);
            CHECK(s.platform_count == 3);
            CHECK(s.enemy_count == 2);

            CHECK(s.invincible >= 0 &&
                  s.invincible <= 2);

            int collected = 0;

            for (int i = 0; i < s.star_count; ++i)
                if (s.stars[i].collected)
                    ++collected;

            CHECK(s.score == collected * 10);

            CHECK(s.enemies[0].x >= 300 &&
                  s.enemies[0].x <= 450);

            CHECK(s.enemies[1].x >= 550 &&
                  s.enemies[1].x <= 740);

            if (s.status == GAME_WON) {
                CHECK(s.score == 60);
                CHECK(s.lives > 0);
            }

            if (s.status == GAME_LOST)
                CHECK(s.lives == 0);

            if (s.status == GAME_PLAYING) {
                CHECK(s.lives > 0);
                CHECK(s.score < 60);
            }

            previous_score = s.score;
            previous_lives = s.lives;
        }
    }

    core_shutdown();

    printf("PASS: 12800 generated game updates\n");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 1;

    if (strcmp(argv[1], "unit") == 0 && argc == 3)
        return unit_tests(argv[2]);

    if (strcmp(argv[1], "integration") == 0)
        return integration_tests();

    if (strcmp(argv[1], "property") == 0)
        return property_tests();

    return 1;
}
