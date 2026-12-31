#include "m3u8.h"
#include "io.h"
#include "miniaudio.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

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

int
write_m3u8(const char *path, const cstr_ar *files, int allow_empty)
{
        FILE *fp;
        int result, ok, added = 0;

        fp = fopen(path, "wx");
        if (!fp)
                return 0;
        ok = fputs(M3U8_HEADER "\n", fp) >= 0;
        for (size_t i = 0; ok && i < files->len; ++i) {
                result = write_track(fp, files->data[i]);
                if (result < 0)
                        ok = 0;
                else if (result > 0)
                        added = 1;
        }
        if (fclose(fp) || !ok || (!added && !allow_empty)) {
                remove(path);
                return 0;
        }
        return 1;
}
