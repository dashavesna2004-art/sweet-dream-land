#ifndef CORE_H
#define CORE_H

#include <stdbool.h>

#define MAX_STARS 16
#define MAX_PLATFORMS 16
#define MAX_ENEMIES 16

typedef struct {
    float x;
    float y;
    bool collected;
 } Star;

typedef struct {
    float x;
    float y;
    float w;
    float h;
} GamePlatform;

typedef struct {
    float x;
    float y;
} Enemy;

typedef enum {
    GAME_PLAYING,
    GAME_WON,
    GAME_LOST
} GameStatus;

typedef struct {
    float x;
    float y;
    int score;
    int star_count;
    Star stars[MAX_STARS];
    int platform_count;
    GamePlatform platforms[MAX_PLATFORMS];
    int enemy_count;
    Enemy enemies[MAX_ENEMIES];
    int lives;
    float invincible;
    GameStatus status;
} GameState;

bool core_init(void);

bool core_update(double dt,
                 bool left,
                 bool right,
                 bool jump,
                 GameState *state);

bool core_reset(void);
void core_shutdown(void);

#endif
