#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>

bool platform_open(void);
bool platform_draw(float x, float y);
void platform_close(void);

#endif
