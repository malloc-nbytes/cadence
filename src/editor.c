#define _GNU_SOURCE
#include "editor.h"
#include "input.h"
#include "io.h"
#include "m3u8.h"
#include "paths.h"
#include "tinyfiledialogs.h"

#include <fcntl.h>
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

static int
valid_name(const char *name)
{
        return name[strspn(name, " \t")] && !strpbrk(name, "/\r\n") &&
               strcmp(name, ".") && strcmp(name, "..") && strcasecmp(name, ".m3u8");
}

static void
rename_playlist(playlist *pl)
{
        char *name, *ext;
        str path;

        name = input_in_minibuffer("New playlist name: ", 0, NULL);
        if (!name)
                return;
        ext = strrchr(name, '.');
        if (ext && !strcasecmp(ext, ".m3u8"))
                *ext = '\0';
        if (!valid_name(name)) {
                tinyfd_messageBox("Rename playlist", "Invalid playlist name.", "ok", "error", 1);
        } else if (strcmp(name, pl->name.chars)) {
                path = str_from_fmt("%.*s%s.m3u8", (int)(get_basename(pl->path.chars) - pl->path.chars),
                                    pl->path.chars, name);
                if (renameat2(AT_FDCWD, pl->path.chars, AT_FDCWD, path.chars, RENAME_NOREPLACE)) {
                        tinyfd_messageBox("Rename playlist", "Cannot rename playlist. Check the name and permissions.", "ok", "error", 1);
                        str_destroy(&path);
                } else {
                        str_destroy(&pl->path);
                        pl->path = path;
                        str_overwrite(&pl->name, name);
                }
        }
        free(name);
}

int
remove_playlist(library *lib, size_t index)
{
        str prompt;
        char *answer;
        int confirmed;

        if (index >= lib->playlists.len)
                return 0;
        prompt = str_from_fmt("Delete playlist \"%s\"? Type yes: ", lib->playlists.data[index].name.chars);
        for (size_t i = 0; i < prompt.len; ++i) {
                if ((unsigned char)prompt.chars[i] < ' ' || prompt.chars[i] == 127)
                        prompt.chars[i] = '?';
        }
        answer = input_in_minibuffer(prompt.chars, 0, NULL);
        confirmed = answer && !strcmp(answer, "yes");
        free(answer);
        str_destroy(&prompt);
        if (!confirmed)
                return 0;
        if (!library_remove_playlist(lib, index)) {
                tinyfd_messageBox("Remove playlist", "Could not delete the playlist file.", "ok", "error", 1);
                return 0;
        }
        return 1;
}

static int
confirm_removal(const playlist *pl)
{
        const char *choices[] = {"no", "yes"};
        ccstr_ar options = { .data = choices, .len = 2 };
        char *answer;
        str prompt;
        int confirmed;

        if (!pl->tracks.len) {
                tinyfd_messageBox("Edit playlist", "This playlist is empty.", "ok", "info", 1);
                return 0;
        }
        prompt = str_from_fmt("Remove track %zu from playlist? ", pl->i+1);
        answer = input_in_minibuffer(prompt.chars, 1, &options);
        confirmed = answer && !strcmp(answer, "yes");
        free(answer);
        str_destroy(&prompt);
        return confirmed;
}

static void
free_files(cstr_ar *files)
{
        for (size_t i = 0; i < files->len; ++i)
                free(files->data[i]);
        array_free(*files);
}

void
edit_playlist(library *lib, playlist *pl)
{
        const char *choices[] = {"rename", "add", "remove"};
        ccstr_ar options = { .data = choices, .len = 3 };
        cstr_ar files = array_empty();
        char *action;
        int ok = 1;

        action = input_in_minibuffer("/edit playlist ", 1, &options);
        if (!action)
                return;
        if (!strcmp(action, "rename"))
                rename_playlist(pl);
        else if (!strcmp(action, "add") && select_tracks(&files))
                ok = edit_m3u8(lib, pl, &files, SIZE_MAX);
        else if (!strcmp(action, "remove") && confirm_removal(pl))
                ok = edit_m3u8(lib, pl, NULL, pl->i);
        if (!ok)
                tinyfd_messageBox("Edit playlist", "Could not save changes. The playlist was not modified.",
                                  "ok", "error", 1);
        free_files(&files);
        free(action);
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

        if (!valid_name(name)) {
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
        free_files(&files);
        free(answer);
        free(dir);
        free(name);
        str_destroy(&path);
        return ok;
}
