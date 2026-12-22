#ifndef GUARD_RANDOM_H
#define GUARD_RANDOM_H

#include "global.h"

u16 Random(void);
u32 Random32(void);
u32 RandomUniform(u32 tag, u32 lo, u32 hi);

#endif // GUARD_RANDOM_H
