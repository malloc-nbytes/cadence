#ifndef PLAYLIST_H_INCLUDED
#define PLAYLIST_H_INCLUDED

#include "array.h"
#include "track.h"
#include "str.h"

typedef struct {
        str name;
        trackp_ar tracks; // borrowed
} playlist;

ARRAY_DEFINE(playlist, playlist_ar);

#endif // PLAYLIST_H_INCLUDED
