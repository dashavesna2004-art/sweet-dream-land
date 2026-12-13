#ifndef CORE_H
#define CORE_H

#include <stdbool.h>

#define MAX_STARS 16

typedef struct {
    float x;
    float y;
    bool collected;
} Star;

typedef struct {
    float x;
    float y;
    int score;
    int star_count;
    Star stars[MAX_STARS];
} GameState;

bool core_init(void);

bool core_update(double dt,
                 bool left,
                 bool right,
                 bool jump,
                 GameState *state);

void core_shutdown(void);

#endif
