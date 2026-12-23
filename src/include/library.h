#ifndef LIBRARY_H_INCLUDED
#define LIBRARY_H_INCLUDED

#include "arena.h"
#include "track.h"
#include "playlist.h"

typedef struct {
        arena track_arena;
        trackp_ar tracks;
        playlist_ar playlists;
} library;

void init_library(library *lib);
void library_destroy(library *lib);

#endif // LIBRARY_H_INCLUDED
