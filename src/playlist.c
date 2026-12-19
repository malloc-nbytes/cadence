#include "playlist.h"
#include "paths.h"
#include "io.h"
#include "array.h"

#include <stdio.h>

playlist_ar
load_playlists(void)
{
        playlist_ar ar;
        char *playlist_dir;
        cstr_ar full_playlist_paths;

        ar = array_empty_explicit(playlist_ar);
        playlist_dir = get_playlists_dir();
        full_playlist_paths = lsdir(playlist_dir, 1);

        for (size_t i = 0; full_playlist_paths.len; ++i) {
                printf("%s\n", full_playlist_paths.data[i]);
        }

        free(playlist_dir);

        return ar;
}
