#ifndef CORE_H
#define CORE_H

#include <stdbool.h>

bool core_init(void);

bool core_update(double dt,
                 bool left,
                 bool right,
                 bool jump,
                 float *x,
                 float *y);

void core_shutdown(void);

#endif
