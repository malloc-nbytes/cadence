#include "library.h"

#include "paths.h"
#include "io.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

static void
truncate_tracks(trackp_ar *tracks, size_t len)
{
        while (tracks->len > len) {
                track *t = tracks->data[--tracks->len];
                str_destroy(&t->path);
                str_destroy(&t->artist);
                str_destroy(&t->title);
                str_destroy(&t->genre);
        }
}

static void
playlist_destroy(playlist *pl)
{
        str_destroy(&pl->name);
        str_destroy(&pl->path);
        array_free(pl->tracks);
}

int
library_remove_playlist(library *lib, size_t index)
{
        if (index >= lib->playlists.len || unlink(lib->playlists.data[index].path.chars))
                return 0;

        playlist_destroy(&lib->playlists.data[index]);
        array_rm_at(lib->playlists, index);
        return 1;
}

void
library_destroy(library *lib)
{
        for (size_t i = 0; i < lib->playlists.len; ++i)
                playlist_destroy(&lib->playlists.data[i]);
        array_free(lib->playlists);
        truncate_tracks(&lib->tracks, 0);
        array_free(lib->tracks);
        arena_destroy(&lib->track_arena);
}

static track *
add_track(library    *lib,
          const char *path,
          const char *artist,
          const char *title,
          uint64_t    duration_ms)
{
        track *t;

        for (size_t i = 0; i < lib->tracks.len; ++i) {
                t = lib->tracks.data[i];
                if (!strcmp(t->path.chars, path))
                        return t;
        }

        t = (track *)arena_alloc(&lib->track_arena, sizeof(*t));
        if (!t)
                return NULL;
        *t = (track) {
                .id = (int64_t)lib->tracks.len,
                .path = str_from(path),
                .artist = str_from(artist),
                .title = str_from(title),
                .genre = str_create(),
                .duration_ms = duration_ms,
        };
        array_append(lib->tracks, t);
        return t;
}

static int
read_line(FILE *fp, char **line, size_t *cap)
{
        ssize_t n = getline(line, cap, fp);

        if (n < 0)
                return feof(fp) ? 0 : -1;
        if (memchr(*line, '\0', (size_t)n))
                return -1;
        while (n && ((*line)[n-1] == '\n' || (*line)[n-1] == '\r'))
                (*line)[--n] = '\0';
        return 1;
}

static int
read_tracks(library *lib, const char *path, trackp_ar *tracks)
{
        size_t start = lib->tracks.len, info_cap = 0, file_cap = 0;
        char *info = NULL, *file = NULL, *end, *artist, *title;
        uintmax_t duration;
        track *t;
        int status, ok = 0;
        FILE *fp = fopen(path, "r");

        if (!fp)
                return 0;
        if (read_line(fp, &info, &info_cap) != 1 ||
            (strcmp(info, "#EXTM3U") && strcmp(info, "\xef\xbb\xbf#EXTM3U")))
                goto done;

        while ((status = read_line(fp, &info, &info_cap)) == 1) {
                if (!*info || (info[0] == '#' && strncmp(info, "#EXTINF", 7)))
                        continue;
                if (strncmp(info, "#EXTINF:", 8) || info[8] < '0' || info[8] > '9')
                        goto done;
                errno = 0;
                duration = strtoumax(info + 8, &end, 10);
                if (errno || duration > UINT64_MAX || *end != ',')
                        goto done;
                artist = end + 1;
                title = strchr(artist, ',');
                if (!title || title == artist || !title[1])
                        goto done;
                *title++ = '\0';

                if (read_line(fp, &file, &file_cap) != 1 || !*file || *file == '#')
                        goto done;
                t = add_track(lib, file, artist, title, duration);
                if (!t)
                        goto done;
                array_append(*tracks, t);
        }
        if (status < 0)
                goto done;

        ok = 1;
 done:
        if (!ok) {
                /* A rejected file must not leave orphan tracks in the library. */
                truncate_tracks(&lib->tracks, start);
                array_free(*tracks);
        }
        free(file);
        free(info);
        fclose(fp);
        return ok;
}

int
library_load_playlist(library *lib, const char *path)
{
        playlist p = {0};

        if (!read_tracks(lib, path, &p.tracks))
                return 0;
        p.name = str_from(get_basename(path));
        p.path = str_from(path);
        str_cut(&p.name, p.name.len - strlen(".m3u8"));
        array_append(lib->playlists, p);
        return 1;
}

int
library_replace_tracks(library *lib, playlist *pl, const char *tmp)
{
        trackp_ar tracks = array_empty();
        size_t start = lib->tracks.len;

        if (!read_tracks(lib, tmp, &tracks))
                return 0;
        if (rename(tmp, pl->path.chars)) {
                truncate_tracks(&lib->tracks, start);
                array_free(tracks);
                return 0;
        }
        // Individual tracks remain owned by the library, including playback history.
        array_free(pl->tracks);
        pl->tracks = tracks;
        if (pl->i >= tracks.len)
                pl->i = tracks.len ? tracks.len-1 : 0;
        return 1;
}

void
init_library(library *lib)
{
        struct stat st;
        char *dir = get_playlists_dir();
        const char *path, *ext;
        cstr_ar files;

        if (!dir)
                return;

        if (!lib->track_arena.block_size)
                arena_init(&lib->track_arena, ARENA_DEFAULT_BLK_SIZE);

        files = lsdir(dir, 1);
        free(dir);

        for (size_t i = 0; i < files.len; ++i) {
                path = files.data[i];
                ext = strrchr(path, '.');
                if (ext && !strcasecmp(ext, ".m3u8") &&
                    stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
                        if (!library_load_playlist(lib, path))
                                fprintf(stderr, "Cannot load playlist: %s\n", path);
                }
                free(files.data[i]);
        }
        array_free(files);
}

