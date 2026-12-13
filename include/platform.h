#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include "core.h"

bool platform_open(void);
bool platform_draw(const GameState *state);
void platform_close(void);

#endif
