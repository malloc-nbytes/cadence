#include "paths.h"
#include "io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOCALSHARE_DIR ".local/share/cadence"
#define PLAYLIST_DIR   LOCALSHARE_DIR "/playlists"

char *
get_playlists_dir(void)
{
        const char *home;
        char *path;

        home = gethome();
        if (!home)
                return NULL;

        path = malloc(strlen(home) + sizeof("/" PLAYLIST_DIR));
        if (!path)
                return NULL;

        strcpy(path, home);
        strcat(path, "/" PLAYLIST_DIR);

        return path;
}

void
init_playlists_dir(void)
{
        char *path;

        path = get_playlists_dir();
        if (!path) {
                perror("get_playlists_dir");
                return;
        }

        if (!is_dir(path) && !create_dir(path))
                perror(path);

        free(path);
}
