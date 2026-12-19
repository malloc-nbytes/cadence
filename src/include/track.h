#ifndef TRACK_H_INCLUDED
#define TRACK_H_INCLUDED

#include "array.h"
#include "str.h"

#include <stdint.h>

typedef track_id uint64_t;

typedef struct {
        track_id id;
        str path;
        str title;
        str artist;
        str genre;
        uint64_t duration_ms;
} track;

ARRAY_DEFINE(track, track_ar);
ARRAY_DEFINE(track *, trackp_ar);

#endif // TRACK_H_INCLUDED
