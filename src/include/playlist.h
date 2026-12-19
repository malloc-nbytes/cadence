#ifndef PLAYLIST_H_INCLUDED
#define PLAYLIST_H_INCLUDED

#include "array.h"
#include "track.h"
#include "str.h"

typedef struct {
        str name;
        track_id_ar songs;
} playlist;

ARRAY_DEFINE(playlist, playlist_ar);

playlist_ar load_playlists(void);

#endif // PLAYLIST_H_INCLUDED
