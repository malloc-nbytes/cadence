#ifndef LIBRARY_H_INCLUDED
#define LIBRARY_H_INCLUDED

#include "arena.h"
#include "array.h"
#include "str.h"

#include <stddef.h>

typedef int64_t track_id;

ARRAY_DEFINE(track_id, track_id_ar);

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

typedef struct {
        str name;
        str path;
        trackp_ar tracks; // borrowed
        size_t i; // currently selected from player
} playlist;

ARRAY_DEFINE(playlist, playlist_ar);

typedef struct {
        arena track_arena;
        trackp_ar tracks;
        playlist_ar playlists;
} library;

void init_library(library *lib);
int library_load_playlist(library *lib, const char *path);
int library_remove_playlist(library *lib, size_t index);
int library_replace_tracks(library *lib, playlist *pl, const char *tmp);
void library_destroy(library *lib);

#endif // LIBRARY_H_INCLUDED
