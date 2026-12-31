#ifndef M3U8_H_INCLUDED
#define M3U8_H_INCLUDED

#include "library.h"

#define M3U8_HEADER "#EXTM3U"

int write_m3u8(const char *path, const cstr_ar *files, int allow_empty);
int edit_m3u8(library *lib, playlist *pl, const cstr_ar *additions, size_t skip);

#endif // M3U8_H_INCLUDED
