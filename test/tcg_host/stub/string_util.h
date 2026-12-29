#ifndef GUARD_STRING_UTIL_H
#define GUARD_STRING_UTIL_H

#include "global.h"

enum StringConvertMode
{
    STR_CONV_MODE_LEFT_ALIGN,
    STR_CONV_MODE_RIGHT_ALIGN,
    STR_CONV_MODE_LEADING_ZEROS
};

u8 *StringCopy(u8 *dst, const u8 *src);
u8 *StringAppend(u8 *dst, const u8 *src);
u8 *StringCopyN(u8 *dest, const u8 *src, u8 n);
u32 StringLength(const u8 *str);
u8 *ConvertIntToDecimalStringN(u8 *dest, s32 value, enum StringConvertMode mode, u8 n);
void StringGet_Nickname(u8 *str);

#endif // GUARD_STRING_UTIL_H
