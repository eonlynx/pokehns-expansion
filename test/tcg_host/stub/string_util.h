#ifndef GUARD_STRING_UTIL_H
#define GUARD_STRING_UTIL_H

#include "global.h"

u8 *StringCopy(u8 *dst, const u8 *src);
u8 *StringAppend(u8 *dst, const u8 *src);
u32 StringLength(const u8 *str);
void StringGet_Nickname(u8 *str);

#endif // GUARD_STRING_UTIL_H
