#include "m3u8.h"
#include "io.h"
#include "miniaudio.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int
write_track(FILE *fp, const char *path)
{
        struct stat st;
        ma_decoder decoder;
        ma_uint64 frames;
        uint64_t ms = 0;
        const char *title, *dot;
        size_t len;

        if (strpbrk(path, "\r\n") || stat(path, &st) || !S_ISREG(st.st_mode))
                return 0;
        if (ma_decoder_init_file(path, NULL, &decoder) != MA_SUCCESS)
                return 0;
        if (ma_decoder_get_length_in_pcm_frames(&decoder, &frames) == MA_SUCCESS &&
            decoder.outputSampleRate)
                ms = frames * 1000 / decoder.outputSampleRate;
        ma_decoder_uninit(&decoder);

        title = get_basename(path);
        dot = strrchr(title, '.');
        len = dot && dot != title ? (size_t)(dot-title) : strlen(title);
        // Cadence expects milliseconds, artist, then title.
        return fprintf(fp, "#EXTINF:%" PRIu64 ",Unknown,%.*s\n%s\n",
                       ms, (int)len, title, path) < 0 ? -1 : 1;
}

static int
append_tracks(FILE *fp, const cstr_ar *files, int allow_empty)
{
        int result, added = 0;

        for (size_t i = 0; i < files->len; ++i) {
                result = write_track(fp, files->data[i]);
                if (result < 0)
                        return 0;
                if (result > 0)
                        added = 1;
        }
        return added || allow_empty;
}

int
write_m3u8(const char *path, const cstr_ar *files, int allow_empty)
{
        FILE *fp;
        int ok;

        fp = fopen(path, "wx");
        if (!fp)
                return 0;
        ok = fputs(M3U8_HEADER "\n", fp) >= 0 && append_tracks(fp, files, allow_empty);
        if (fclose(fp) || !ok) {
                remove(path);
                return 0;
        }
        return 1;
}

// Preserve comments and per-entry metadata, even for duplicate or offline tracks.
static int
copy_entries(FILE *out, const playlist *pl, size_t skip)
{
        FILE *in;
        char *line = NULL;
        size_t cap = 0, index = 0;
        int ok = 0, newline = 1;
        ssize_t len;

        in = fopen(pl->path.chars, "r");
        if (!in)
                return 0;
        while ((len = getline(&line, &cap, in)) >= 0) {
                if (!strncmp(line, "#EXTINF:", 8)) {
                        if (index >= pl->tracks.len || (index != skip && fputs(line, out) < 0))
                                goto done;
                        len = getline(&line, &cap, in);
                        if (len <= 0 || strcspn(line, "\r\n") != pl->tracks.data[index]->path.len ||
                            strncmp(line, pl->tracks.data[index]->path.chars, pl->tracks.data[index]->path.len))
                                goto done;
                        if (index++ == skip)
                                continue;
                }
                if (fwrite(line, 1, (size_t)len, out) != (size_t)len)
                        goto done;
                newline = line[len-1] == '\n';
        }
        ok = feof(in) && index == pl->tracks.len && (newline || fputc('\n', out) != EOF);
 done:
        free(line);
        fclose(in);
        return ok;
}

int
edit_m3u8(library *lib, playlist *pl, const cstr_ar *additions, size_t skip)
{
        str tmp = str_from_fmt("%s.XXXXXX", pl->path.chars);
        int fd, ok = 0;
        FILE *fp;

        fd = mkstemp(tmp.chars);
        if (fd < 0)
                goto done;
        fp = fdopen(fd, "w");
        if (!fp) {
                close(fd);
        } else {
                ok = copy_entries(fp, pl, skip) && (!additions || append_tracks(fp, additions, 0));
                if (fclose(fp) || !ok || !library_replace_tracks(lib, pl, tmp.chars))
                        ok = 0;
        }
        if (!ok)
                remove(tmp.chars);
 done:
        str_destroy(&tmp);
        return ok;
}
