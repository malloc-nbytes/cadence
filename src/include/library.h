#ifndef LIBRARY_H_INCLUDED
#define LIBRARY_H_INCLUDED

#include "array.h"
#include "track.h"
#include "playlist.h"

typedef struct {
        playlist_ar playlists;
        track_ar tracks;
} library;

#endif // LIBRARY_H_INCLUDED
