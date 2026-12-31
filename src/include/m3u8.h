#ifndef M3U8_H_INCLUDED
#define M3U8_H_INCLUDED

#include "array.h"

#define M3U8_HEADER "#EXTM3U"

int write_m3u8(const char *path, const cstr_ar *files, int allow_empty);

#endif // M3U8_H_INCLUDED
