#include "editor.h"
#include "input.h"
#include "io.h"
#include "m3u8.h"
#include "paths.h"
#include "tinyfiledialogs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static int
compare_paths(const void *a, const void *b)
{
        const char *const *left = a;
        const char *const *right = b;

        return strcmp(*left, *right);
}

static int
select_tracks(cstr_ar *files)
{
        const char *choices[] = {"folder", "files"};
        ccstr_ar options = { .data = choices, .len = 2 };
        const char *patterns[] = {"*.wav", "*.mp3", "*.flac", "*.WAV", "*.MP3", "*.FLAC"};
        const char *selection;
        char *choice, *copy, *cursor, *file, *path;
        int folder;

        choice = input_in_minibuffer("Folder or files? ", 1, &options);
        if (!choice)
                return 0;
        folder = !strcmp(choice, "folder");
        free(choice);

        if (folder) {
                selection = tinyfd_selectFolderDialog("Select music folder", NULL);
                if (!selection)
                        return 0;
                *files = lsdir(selection, 1);
                if (files->len > 1)
                        qsort(files->data, files->len, sizeof(*files->data), compare_paths);
                return 1;
        }

        selection = tinyfd_openFileDialog("Select tracks", NULL,
                                          sizeof(patterns)/sizeof(patterns[0]),
                                          patterns, "Audio files", 1);
        if (!selection)
                return 0;

        // tinyfiledialogs owns the pipe-separated result.
        copy = strdup(selection);
        if (!copy)
                return 0;
        cursor = copy;
        while ((file = strsep(&cursor, "|"))) {
                path = realpath(file, NULL);
                if (path)
                        array_append(*files, path);
        }
        free(copy);
        return 1;
}

int
create_playlist(library *lib)
{
        const char *choices[] = {"yes", "no"};
        ccstr_ar yesno = { .data = choices, .len = 2 };
        cstr_ar files = array_empty();
        char *name, *dir = NULL, *answer = NULL;
        const char *error = NULL, *ext;
        str path = {0};
        int add, ok = 0;

        name = input_in_minibuffer("Name: ", 0, NULL);
        if (!name)
                return 0;
        ext = strrchr(name, '.');

        if (!name[strspn(name, " \t")] || strpbrk(name, "/\r\n") ||
            !strcmp(name, ".") || !strcmp(name, "..") || !strcasecmp(name, ".m3u8")) {
                error = "Enter a valid playlist name without slashes.";
                goto done;
        }
        dir = get_playlists_dir();
        if (!dir || (!is_dir(dir) && !create_dir(dir))) {
                error = "Cannot open the playlists directory.";
                goto done;
        }
        path = str_from_fmt("%s/%s%s", dir, name,
                            ext && !strcasecmp(ext, ".m3u8") ? "" : ".m3u8");
        if (file_exists(path.chars)) {
                error = "A playlist with this name already exists.";
                goto done;
        }

        answer = input_in_minibuffer("Add tracks? ", 1, &yesno);
        if (!answer)
                goto done;
        add = !strcmp(answer, "yes");
        if (add && !select_tracks(&files))
                goto done;
        if (!write_m3u8(path.chars, &files, !add)) {
                error = "Cannot save playlist. Check permissions and select playable audio files.";
                goto done;
        }
        if (!library_load_playlist(lib, path.chars)) {
                remove(path.chars);
                error = "Cannot load the new playlist.";
                goto done;
        }
        ok = 1;
 done:
        if (error)
                tinyfd_messageBox("New playlist", error, "ok", "error", 1);
        for (size_t i = 0; i < files.len; ++i)
                free(files.data[i]);
        array_free(files);
        free(answer);
        free(dir);
        free(name);
        str_destroy(&path);
        return ok;
}
