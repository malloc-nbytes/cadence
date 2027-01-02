#define _GNU_SOURCE
#include "miniaudio.h"
#include "player.h"
#include "term.h"
#include "global.h"
#include "colors.h"
#include "audio.h"
#include "logos.h"
#include "input.h"
#include "commands.h"
#include "editor.h"

#include <assert.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define INCREMENT_TRACK_INDEX(ctx) \
        do { \
                if (!((ctx).lib->playlists.data[(ctx).current.playlist.i].i \
                      >= (ctx).lib->playlists.data[(ctx).current.playlist.i].tracks.len-1)) \
                        ++(ctx).lib->playlists.data[(ctx).current.playlist.i].i; \
        } while (0)

#define DECREMENT_TRACK_INDEX(ctx) \
        do { \
                if (!((ctx).lib->playlists.data[(ctx).current.playlist.i].i == 0)) \
                        --(ctx).lib->playlists.data[(ctx).current.playlist.i].i;  \
        } while (0)

#define INCREMENT_PLAYLIST_INDEX(ctx) \
        do { \
                if (!((ctx).current.playlist.i >= (ctx).lib->playlists.len-1))  \
                        ++(ctx).current.playlist.i; \
        } while (0)

#define DECREMENT_PLAYLIST_INDEX(ctx) \
        do { \
                if (!((ctx).current.playlist.i == 0)) \
                        --(ctx).current.playlist.i; \
        } while (0)

#define VOLUME_DEFAULT 50
#define VOLUME_STEP    10
#define VOLUME_MAX     100

#define PANE_PLAYLISTS  1
#define PANE_TRACKS     2
#define PANE_VISUALIZER 3
#define PANE_HISTORY    4
#define PANE_INFO       5

typedef uint32_t pane_t;

typedef enum {
        STATE_NONE              = 1 << 0,
        STATE_PLAYLIST_OPEN     = 1 << 1,
        STATE_TRACKS_OPEN       = 1 << 2,
        STATE_TRACK_INFO_OPEN   = 1 << 3,
} player_state;

typedef struct {
        track *track;
        size_t playlist_index; // SIZE_MAX if the playlist was deleted
        size_t index;
        int removed;
} histent;

ARRAY_DEFINE(histent, histent_ar);
ARRAY_DEFINE(size_t, index_ar);

typedef struct {
        atomic_uint level;
        float trail[32];
        float ripple;
        float phase;
} visualizer;

typedef enum {
        NEXT_TRACK_MODE_INORDER = 0,
        NEXT_TRACK_MODE_SHUFFLE,
        NEXT_TRACK_MODE_LOOP,
} next_track_mode;

struct player_context {
        library *lib;
        player_state state;
        pane_t pane;
        struct {
                size_t playlists;
                size_t tracks;
        } scroll;
        struct {
                struct {
                        size_t i;
                        playlist *actual;
                } playlist;
                struct {
                        track_id id;
                        track *actual;
                } track;
        } current;
        histent_ar history;
        playback audio;
        int volume;
        visualizer vis;
        next_track_mode mode;
        index_ar shuffle;
};

typedef struct {
        size_t x0;
        size_t y0;
        size_t x1;
        size_t y1;
} vec4;

static vec4
pane_dims(const player_context *ctx,
          pane_t                pane)
{
        size_t w, h, bottom;

        w = g_config.term.w;
        h = g_config.term.h;
        bottom = ctx->state & STATE_TRACK_INFO_OPEN ? h/2 : h;

        if ((ctx->state & STATE_NONE) || !ctx->state)
                return (vec4) { .x0 = 2, .y0 = 1, .x1 = w-2, .y1 = h-1, };

        if (pane == PANE_PLAYLISTS) {
                return (vec4) {
                        .x0 = 2,
                        .y0 = 1,
                        .x1 = ctx->state & STATE_TRACKS_OPEN ? (w-2)/2 : w-2,
                        .y1 = bottom,
                };
        }

        if (pane == PANE_TRACKS) {
                return (vec4) {
                        .x0 = ctx->state & STATE_PLAYLIST_OPEN ? w/2 + 2 : 2,
                        .y0 = 1,
                        .x1 = w-2,
                        .y1 = bottom,
                };
        }

        if (pane == PANE_VISUALIZER) {
                // Can only be opened if everything else is opened, so no checking needed.
                return (vec4) { .x0 = 2, .y0 = h/2 + 1, .x1 = w/2 - 2, .y1 = h-1 };
        }

        if (pane == PANE_HISTORY) {
                // Can only be opened if everything else is opened, so no checking needed.
                return (vec4) { .x0 = w/2 + 2, .y0 = h/2 + 1, .x1 = w/2 + (w/2/2) - 2, .y1 = h };
        }

        if (pane == PANE_INFO) {
                // Can only be opened if everything else is opened, so no checking needed.
                return (vec4) { .x0 = w/2 + (w/2/2) + 2, .y0 = h/2 + 1, .x1 = w-2, .y1 = h };
        }

        assert(!"unhandled pane");
}

static size_t
scroll_offset(size_t offset,
              size_t selected,
              size_t count,
              size_t height)
{
        if (!height || count <= height)
                return 0;

        if (offset > count-height)
                offset = count-height;

        if (selected < offset)
                return selected;

        if (selected-offset >= height)
                return selected-height+1;

        return offset;
}

static int
set_volume(player_context *ctx,
          int              volume)
{
        ma_result result;

        if (volume < 0)
                volume = 0;
        else if (volume > VOLUME_MAX)
                volume = VOLUME_MAX;

        result = ma_engine_set_volume(&ctx->audio.engine,
                                      (float)volume / (float)VOLUME_MAX);

        if (result != MA_SUCCESS)
                return 0;

        ctx->volume = volume;

        return 1;
}

static int
play_track(player_context *ctx,
           track          *trak)
{
        ma_result result;

        if (ctx->audio.current) {
                ma_sound_uninit(&ctx->audio.sound);
                ctx->audio.current = NULL;
                ctx->audio.duration = 0.f;
        }

        result = ma_sound_init_from_file(&ctx->audio.engine,
                                         trak->path.chars,
                                         MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION,
                                         NULL,
                                         NULL,
                                         &ctx->audio.sound);

        if (result != MA_SUCCESS)
                return 0;

        ma_sound_set_looping(&ctx->audio.sound, ctx->mode == NEXT_TRACK_MODE_LOOP);
        result = ma_sound_start(&ctx->audio.sound);
        if (result != MA_SUCCESS) {
                ma_sound_uninit(&ctx->audio.sound);
                return 0;
        }

        ctx->audio.current = trak;
        ctx->current.track.id = trak->id;
        ctx->current.track.actual = trak;
        ctx->audio.duration = track_duration(&ctx->audio);

        if (ctx->audio.duration <= 0.f)
                ctx->audio.duration = (float)trak->duration_ms / 1000.f;

        return 1;
}

static void
draw_borders(const player_context *ctx)
{
        size_t w, h;
        int none;
        int playlist_;
        int tracks;
        int track_info;

        w = g_config.term.w;
        h = g_config.term.h;

        none = (ctx->state & STATE_NONE) || !ctx->state;
        playlist_ = ctx->state & STATE_PLAYLIST_OPEN;
        tracks = ctx->state & STATE_TRACKS_OPEN;
        track_info = ctx->state & STATE_TRACK_INFO_OPEN;

        gotoxy(0, 0); putchar('+');
        gotoxy(0, h); putchar('+');
        gotoxy(w, 0); putchar('+');
        gotoxy(w, h); putchar('+');

        if (none || (playlist_ && !tracks && !track_info)) {
                gotoxy(1, 0);
                for (size_t i = 0; i < w-2; ++i)
                        putchar('-');
                gotoxy(1, h);
                for (size_t i = 0; i < w-2; ++i)
                        putchar('-');

                for (size_t i = 1; i < h; ++i) {
                        gotoxy(0, i);
                        putchar('|');
                        gotoxy(w-1, i);
                        putchar('|');
                }
        } else if (playlist_ && tracks && !track_info) {
                gotoxy(1, 0);
                for (size_t i = 0; i < w-2; ++i) {
                        if (i == (w-2)/2)
                                putchar('+');
                        else
                                putchar('-');
                }
                gotoxy(1, h);
                for (size_t i = 0; i < w-2; ++i) {
                        if (i == (w-2)/2)
                                putchar('+');
                        else
                                putchar('-');
                }

                for (size_t i = 1; i < h; ++i) {
                        gotoxy(0, i);
                        putchar('|');
                        gotoxy(w-1, i);
                        putchar('|');
                }

                for (size_t i = 1; i < h; ++i) {
                        gotoxy(w/2, i);
                        putchar('|');
                }
        } else if (playlist_ && tracks && track_info) {
                gotoxy(1, 0);
                for (size_t i = 0; i < w-2; ++i) {
                        if (i == (w-2)/2)
                                putchar('+');
                        else
                                putchar('-');
                }
                gotoxy(1, h);
                for (size_t i = 0; i < w-2; ++i) {
                        if (i == (w-2)/2)
                                putchar('+');
                        else
                                putchar('-');
                }

                for (size_t i = 1; i < h; ++i) {
                        gotoxy(0, i);
                        if (i == h/2)
                                putchar('+');
                        else
                                putchar('|');
                        gotoxy(w-1, i);
                        if (i == h/2)
                                putchar('+');
                        else
                                putchar('|');
                }

                for (size_t i = 1; i < h; ++i) {
                        gotoxy(w/2, i);
                        if (i == h/2)
                                putchar('+');
                        else
                                putchar('|');
                }

                gotoxy(1, h/2);
                for (size_t i = 0; i < w-2; ++i) {
                        if (i == (w-2)/2)
                                putchar('+');
                        else
                                putchar('-');
                }

                for (size_t i = 0; i < h/2 + 1; ++i) {
                        gotoxy(w/2 + (w/2/2), h/2 + i);
                        if (i == 0 || i == h/2)
                                putchar('+');
                        else
                                putchar('|');
                }
        }
}

static void
clear_pane(const player_context *ctx,
           pane_t                pane)
{
        vec4 v;

        v = pane_dims(ctx, pane);

        if (pane == PANE_PLAYLISTS) {
                assert(!"unimplemented");
        } else if (pane == PANE_TRACKS) {
                if (!(ctx->state & STATE_TRACKS_OPEN))
                        return;
                v = pane_dims(ctx, pane);
                for (size_t i = v.y0; i < v.y1; ++i) {
                        gotoxy(v.x0, i);
                        for (size_t j = v.x0; j < v.x1; ++j)
                                putchar(' ');
                }
        } else if (pane == PANE_INFO) {
                if (!(ctx->state & STATE_TRACK_INFO_OPEN))
                        return;
                for (size_t i = v.y0; i < v.y1; ++i) {
                        gotoxy(v.x0, i);
                        for (size_t j = v.x0; j < v.x1; ++j)
                                putchar(' ');
                }
        } else if (pane == PANE_HISTORY) {
                if (!(ctx->state & STATE_TRACK_INFO_OPEN))
                        return;
                for (size_t i = v.y0; i < v.y1; ++i) {
                        gotoxy(v.x0, i);
                        for (size_t j = v.x0; j < v.x1; ++j)
                                putchar(' ');
                }
        } else {
                assert(!"unknown pane");
        }
}

static void
draw_spinner(void)
{
        static const char spinner[] = {'|', '/', '-', '\\'};
        static size_t frame;

        printf(" %c", spinner[frame/10]);
        frame = (frame+1) % (10*sizeof(spinner));
}

static size_t
draw_text(const char *s, size_t width)
{
        // clip at character boundaries and return the unused terminal columns
        mbstate_t state = {0};
        wchar_t ch;
        size_t n;
        int cols;

        while (width && s && *s) {
                n = mbrtowc(&ch, s, MB_CUR_MAX, &state);
                if (n == (size_t)-1 || n == (size_t)-2) {
                        state = (mbstate_t){0};
                        n = 1;
                        cols = -1;
                } else {
                        cols = wcwidth(ch);
                }
                if (cols < 0) {
                        putchar('?');
                        --width;
                } else {
                        if ((size_t)cols > width)
                                break;
                        fwrite(s, 1, n, stdout);
                        width -= (size_t)cols;
                }
                s += n;
        }
        return width;
}

static void
draw_tracks(player_context *ctx)
{
        vec4 v;
        const playlist *pl;
        size_t n, height, width, offset;

        if (!(ctx->state & STATE_TRACKS_OPEN))
                return;

        if (!ctx->current.playlist.actual) {
                clear_pane(ctx, PANE_TRACKS);
                return;
        }

        v = pane_dims(ctx, PANE_TRACKS);
        pl = ctx->current.playlist.actual;
        n = pl->tracks.len;

        if (v.y1 <= v.y0 || v.x1 <= v.x0)
                return;

        height = v.y1-v.y0;
        width = v.x1-v.x0;

        ctx->scroll.tracks = scroll_offset(ctx->scroll.tracks,
                                           pl->i, n, height);
        offset = ctx->scroll.tracks;

        if (ctx->pane != PANE_TRACKS)
                printf(GRAY);

        for (size_t row = 0; row < height; ++row) {
                const track *trak;
                size_t i, remaining;

                i = offset+row;

                gotoxy(v.x0, v.y0+row);
                if (i >= n) {
                        printf("%*s", (int)width, "");
                        continue;
                }

                trak = pl->tracks.data[i];

                if (i == pl->i)
                        printf(INVERT);

                if (trak->id == ctx->current.track.id)
                        printf(YELLOW BOLD);

                remaining = draw_text(trak->title.chars, width);

                if (i == pl->i || trak->id == ctx->current.track.id) {
                        printf(RESET);
                        if (ctx->pane != PANE_TRACKS)
                                printf(GRAY);
                }
                printf("%*s", (int)remaining, "");
        }

        if (ctx->pane != PANE_TRACKS)
                printf(RESET);
}

static void
draw_playlists(player_context *ctx)
{
        const playlist_ar *playlists;
        size_t height, width, offset;
        vec4 v;

        if (!(ctx->state & STATE_PLAYLIST_OPEN))
                return;

        playlists = &ctx->lib->playlists;
        v = pane_dims(ctx, PANE_PLAYLISTS);

        if (v.y1 <= v.y0 || v.x1 <= v.x0)
                return;

        height = v.y1-v.y0;
        width = v.x1-v.x0;

        ctx->scroll.playlists = scroll_offset(ctx->scroll.playlists,
                                              ctx->current.playlist.i,
                                              playlists->len, height);
        offset = ctx->scroll.playlists;

        if (ctx->pane != PANE_PLAYLISTS)
                printf(GRAY);

        for (size_t row = 0; row < height; ++row) {
                const str *name;
                size_t i, remaining;

                i = offset+row;

                gotoxy(v.x0, v.y0+row);
                if (i >= playlists->len) {
                        remaining = width;
                        if (!playlists->len && row == 0)
                                remaining = draw_text("Use /" COMMAND_NEW " to add a playlist.", width);
                        printf("%*s", (int)remaining, "");
                        continue;
                }

                name = &playlists->data[i].name;

                if (i == ctx->current.playlist.i)
                        printf(INVERT);

                remaining = draw_text(name->chars, width);

                if (i == ctx->current.playlist.i) {
                        printf(RESET);
                        if (ctx->pane != PANE_PLAYLISTS)
                                printf(GRAY);
                }
                printf("%*s", (int)remaining, "");
        }

        if (ctx->pane != PANE_PLAYLISTS)
                printf(RESET);
}

static void
capture_level(void *userdata, float *frames, ma_uint64 count)
{
        visualizer *vis = userdata;
        float power = 0.f;

        if (!count)
                return;
        for (ma_uint64 i = 0; i < count * 2; ++i)
                power += frames[i] * frames[i];
        power /= 2.f * (float)count;
        atomic_store_explicit(&vis->level, (unsigned)(fminf(power, 1.f) * 1000000.f),
                              memory_order_relaxed);
}

static void
draw_visualizer(player_context *ctx, vec4 v)
{
        static const float full_scale_rms = .60f;
        static const float ripple_threshold = .20f;
        const size_t rows = sizeof(logo_thorn)/sizeof(logo_thorn[0]);
        visualizer *vis = &ctx->vis;
        const size_t steps = sizeof(vis->trail)/sizeof(vis->trail[0]);
        const int paused = player_is_paused(ctx);
        size_t w, h, left, top, width = 0;
        float level, depth;

        if (v.y1 < v.y0 || v.x1 < v.x0)
                return;
        w = v.x1 - v.x0 + 1;
        h = v.y1 - v.y0 + 1;
        for (size_t i = 0; i < rows; ++i) {
                if (strlen(logo_thorn[i]) > width)
                        width = strlen(logo_thorn[i]);
        }

        if (paused) {
                fputs(GRAY DIM, stdout);
                level = 0.f;
        } else {
                level = sqrtf((float)atomic_load_explicit(&vis->level, memory_order_relaxed) / 1000000.f);
        }
        memmove(vis->trail+1, vis->trail, (steps-1) * sizeof(float));
        vis->trail[0] = fmaxf(fminf(level / full_scale_rms, 1.f), vis->trail[1] * .82f);
        vis->ripple *= .8f;

        if (w < width + 8 || h < rows + 4) {
                // scroll recent levels from right to left
                for (size_t y = 0; y < h; ++y) {
                        gotoxy(v.x0, v.y0+y);
                        if (!paused)
                                fputs(y < h/5 ? YELLOW : y < h/2 ? MAGENTA : CYAN, stdout);
                        for (size_t x = 0; x < w; ++x) {
                                size_t index = (w-1-x) * steps / w;
                                float height = vis->trail[index] * (float)h;

                                putchar(height >= (float)(h-y) - .5f ? '#' : ' ');
                        }
                }
                fputs(RESET, stdout);
                return;
        }

        left = (w-width)/2;
        top = (h-rows)/2;

        // loud passages ripple gently. A sudden hit adds a short, stronger kick
        if (level > ripple_threshold) {
                float attack = fmaxf(0.f, vis->trail[0] - vis->trail[1]);
                float drive = (level - ripple_threshold) / fmaxf(.01f, full_scale_rms - ripple_threshold);

                vis->ripple = fmaxf(vis->ripple, fminf(2.f, drive + 3.f * attack));
        }
        vis->phase = fmodf(vis->phase + .65f, 6.2831853f);

        // mirror the waveform around the logo. One row spans about two columns
        depth = fminf((float)left, 2.f * (float)top);
        for (size_t y = 0; y < h; ++y) {
                float dy = fabsf(2.f * (float)y + 1.f - (float)(2*top+rows));
                size_t logo_x = left;
                int previous = 0;

                if (y >= top && y < top+rows && vis->ripple >= .5f) {
                        float wave = sinf(.72f * (float)(y-top) - vis->phase);
                        logo_x = (size_t)((long)left + lroundf(vis->ripple * wave));
                }

                gotoxy(v.x0, v.y0+y);
                for (size_t x = 0; x < w; ++x) {
                        float dx, distance, angle, radius;
                        size_t index;
                        int glyph;

                        if (x == logo_x && y >= top && y < top+rows) {
                                if (paused)
                                        printf("%-*s", (int)width, logo_thorn[y-top]);
                                else
                                        printf(RESET BOLD "%-*s" RESET, (int)width, logo_thorn[y-top]);
                                previous = 0;
                                x += width-1;
                                continue;
                        }
                        dx = fabsf((float)x + .5f - (float)left - (float)width/2.f);
                        distance = hypotf(fmaxf(0.f, dx-(float)width/2.f+4.f),
                                          fmaxf(0.f, dy-(float)rows+4.f)) - 4.f;
                        angle = atan2f(dx/(float)width, dy/(2.f*(float)rows));
                        index = (size_t)(angle * (2.f / 3.141593f) * (float)(steps-1));
                        radius = 1.f + (depth-1.f) * (.35f*vis->trail[0] + .65f*vis->trail[index]);
                        glyph = distance > radius ? ' ' : distance < 1.1f ? '.' :
                                distance > radius-1.5f ? '#' : '+';
                        if (!paused && glyph != ' ' && glyph != previous) {
                                fputs(glyph == '.' ? CYAN : glyph == '+' ? MAGENTA : YELLOW, stdout);
                                previous = glyph;
                        }
                        putchar(glyph);
                }
        }
        fputs(RESET, stdout);
}

static void
draw_history(const player_context *ctx)
{
        vec4 v;
        size_t n, height, width, offset;

        if (!(ctx->state & STATE_TRACK_INFO_OPEN))
                return;

        v = pane_dims(ctx, PANE_HISTORY);
        n = ctx->history.len;

        if (v.y1 <= v.y0 || v.x1 <= v.x0)
                return;

        height = v.y1-v.y0;
        width = v.x1-v.x0;
        offset = n > height ? n-height : 0;

        for (size_t row = 0; row < height; ++row) {
                size_t i = offset+row, remaining = width;

                gotoxy(v.x0, v.y0+row);
                if (i < n && width > 4) {
                        const track *t = ctx->history.data[i].track;
                        int latest = i == n-1;

                        if (latest)
                                printf(INVERT);
                        printf("> ");
                        remaining = draw_text(t->title.chars, width-(latest ? 4u : 2u));
                        if (latest) {
                                printf(RESET);
                                draw_spinner();
                        }
                }
                printf("%*s", (int)remaining, "");
        }
}

static void
format_time(char     *buf,
            size_t    cap,
            unsigned  seconds)
{
        unsigned h, m, s;

        h = seconds/3600;
        m = seconds/60%60;
        s = seconds%60;

        if (h)
                snprintf(buf, cap, "%u:%02u:%02u", h, m, s);
        else
                snprintf(buf, cap, "%02u:%02u", m, s);
}

static void
format_volume(char   *buf,
              size_t  cap,
              int     volume)
{
        char bar[11];
        int filled;

        filled = volume/VOLUME_STEP;

        for (int i = 0; i < 10; ++i)
                bar[i] = i < filled ? '#' : '-';

        bar[10] = 0;

        snprintf(buf, cap, "[%s] %d%%", bar, volume);
}

static void
draw_info(const player_context *ctx)
{
        vec4 v;
        const track *t;
        static const char *const modes[] = {
                [NEXT_TRACK_MODE_INORDER] = "In order",
                [NEXT_TRACK_MODE_SHUFFLE] = "Shuffle",
                [NEXT_TRACK_MODE_LOOP] = "Loop",
        };
        static const char *const labels[] = {
                "Title: ",
                "Artist: ",
                "Genre: ",
                "Time: ",
                "Vol: ",
                "Mode: ",
                "Path: ",
                "ID: ",
        };
        const char *values[sizeof(labels)/sizeof(labels[0])];
        char id[32];
        char elapsed[32];
        char remaining[32];
        char duration[80];
        char volume[32];
        float pos, len;

        if (!(ctx->state & STATE_TRACK_INFO_OPEN))
                return;

        v = pane_dims(ctx, PANE_INFO);
        t = ctx->current.track.actual;

        assert(t);

        if (v.x1 <= v.x0 || v.y1 <= v.y0)
                return;

        pos = track_position(&ctx->audio);
        len = ctx->audio.duration;

        if (len > 0.f) {
                pos = fminf(fmaxf(pos, 0.f), len);

                if (ctx->audio.current && ma_sound_at_end(&ctx->audio.sound))
                        pos = len;

                format_time(elapsed, sizeof(elapsed), (unsigned)pos);
                format_time(remaining, sizeof(remaining), (unsigned)ceilf(len-pos));

                snprintf(duration, sizeof(duration), "%s / -%s", elapsed, remaining);
        } else {
                format_time(elapsed, sizeof(elapsed), (unsigned)fmaxf(pos, 0.f));
                snprintf(duration, sizeof(duration), "%s / --:--", elapsed);
        }

        format_volume(volume, sizeof(volume), ctx->volume);
        snprintf(id, sizeof(id), "%lld", (long long)t->id);

        values[0] = t->title.len ? t->title.chars : "<unknown>";
        values[1] = t->artist.len ? t->artist.chars : "<unknown>";
        values[2] = t->genre.len ? t->genre.chars : "<unknown>";
        values[3] = duration;
        values[4] = volume;
        values[5] = modes[ctx->mode];
        values[6] = t->path.len ? t->path.chars : "<unknown>";
        values[7] = id;

        for (size_t i = 0; i < sizeof(labels)/sizeof(labels[0]) && v.y0+i < v.y1; ++i) {
                size_t space;

                gotoxy(v.x0, v.y0+i);
                /* space = draw_text(labels[i], v.x1-v.x0); */
                /* space = draw_text(values[i], space); */
                space = v.x1-v.x0;

                if (!((i == 3 || i == 4) &&
                      strlen(labels[i])+strlen(values[i]) > space))
                        space = draw_text(labels[i], space);

                space = draw_text(values[i], space);

                printf("%*s", (int)space, "");
        }
}

static void
down(player_context *ctx)
{
        if (!ctx->lib->playlists.len ||
            (ctx->pane == PANE_TRACKS && !ctx->current.playlist.actual->tracks.len))
                return;
        if (ctx->pane == PANE_PLAYLISTS)
                INCREMENT_PLAYLIST_INDEX(*ctx);
        else if (ctx->pane == PANE_TRACKS)
                INCREMENT_TRACK_INDEX(*ctx);
}

static void
up(player_context *ctx)
{
        if (ctx->pane == PANE_PLAYLISTS)
                DECREMENT_PLAYLIST_INDEX(*ctx);
        else if (ctx->pane == PANE_TRACKS)
                DECREMENT_TRACK_INDEX(*ctx);
}

static void
start_track(player_context *ctx, playlist *pl, size_t index)
{
        track *trak;

        if (index >= pl->tracks.len)
                return;
        trak = pl->tracks.data[index];
        if (!play_track(ctx, trak))
                return;

        if (!(ctx->state & STATE_TRACK_INFO_OPEN)) {
                clear_terminal();
                ctx->state |= STATE_TRACK_INFO_OPEN;
        }
        array_append(ctx->history, ((histent) {
                .track = trak,
                .playlist_index = (size_t)(pl - ctx->lib->playlists.data),
                .index = index,
        }));
}

static void
cycle_mode(player_context *ctx)
{
        if (ctx->mode == NEXT_TRACK_MODE_LOOP)
                ctx->mode = NEXT_TRACK_MODE_INORDER;
        else
                ++ctx->mode;

        array_free(ctx->shuffle);
        if (ctx->audio.current)
                ma_sound_set_looping(&ctx->audio.sound, ctx->mode == NEXT_TRACK_MODE_LOOP);
}

static size_t
shuffle_next(index_ar *bag, size_t current, size_t n)
{
        size_t choices, pick, next;

        if (n == 1)
                return 0;

        if (!bag->len) {
                // Count the playing track as the first pick of the first round.
                int first = !bag->data;

                for (size_t i = 0; i < n; ++i) {
                        if (i != current)
                                array_append(*bag, i);
                }
                choices = bag->len;
                // In later rounds allow it again, but not as the first pick.
                if (!first && current < n)
                        array_append(*bag, current);
        } else {
                choices = bag->len;
        }

        pick = arc4random_uniform((uint32_t)choices);
        next = bag->data[pick];
        bag->data[pick] = bag->data[--bag->len];
        return next;
}

static void
previous_track(player_context *ctx)
{
        histent previous;

        if (!ctx->audio.current)
                return;
        if (ctx->history.len < 2 || track_position(&ctx->audio) >= 3.f) {
                ma_sound_seek_to_pcm_frame(&ctx->audio.sound, 0);
                return;
        }

        previous = ctx->history.data[ctx->history.len-2];
        if (play_track(ctx, previous.track)) {
                --ctx->history.len;
                // History can take us back to a different playlist.
                array_free(ctx->shuffle);
        }
}

static void
next_track(player_context *ctx)
{
        histent last;
        playlist *pl;
        size_t n;

        if (!ctx->audio.current)
                return;

        // The user may be browsing a different playlist.
        last = ctx->history.data[ctx->history.len-1];
        if (last.playlist_index == SIZE_MAX)
                return;
        pl = &ctx->lib->playlists.data[last.playlist_index];
        n = pl->tracks.len;
        if (!n)
                return;
        if (ctx->mode == NEXT_TRACK_MODE_SHUFFLE)
                start_track(ctx, pl, shuffle_next(&ctx->shuffle, last.removed ? SIZE_MAX : last.index, n));
        else
                start_track(ctx, pl, (last.index + (last.removed ? 0u : 1u)) % n);
}

void
player_update(player_context *ctx)
{
        if (!ctx || !ctx->audio.current || !ma_sound_at_end(&ctx->audio.sound))
                return;

        if (ctx->mode == NEXT_TRACK_MODE_LOOP)
                ma_sound_start(&ctx->audio.sound);
        else
                next_track(ctx);
}

static void
choose(player_context *ctx)
{
        if (!ctx->lib->playlists.len)
                return;
        if (ctx->pane == PANE_PLAYLISTS) {
                playlist *pl;

                pl = &ctx->lib->playlists.data[ctx->current.playlist.i];

                if (pl != ctx->current.playlist.actual)
                        ctx->scroll.tracks = 0;

                clear_pane(ctx, PANE_TRACKS);
                ctx->state |= STATE_TRACKS_OPEN;
                ctx->pane = PANE_TRACKS;
                ctx->current.playlist.actual = pl;
        } else if (ctx->pane == PANE_TRACKS) {
                playlist *pl = ctx->current.playlist.actual;

                array_free(ctx->shuffle);
                start_track(ctx, pl, pl->i);
        }
}

static void
jump_to_playing(player_context *ctx)
{
        const histent *last;

        if (!ctx->audio.current || !ctx->history.len)
                return;
        last = &ctx->history.data[ctx->history.len-1];
        if (last->playlist_index >= ctx->lib->playlists.len || last->removed)
                return;

        ctx->current.playlist.i = last->playlist_index;
        ctx->pane = PANE_PLAYLISTS;
        choose(ctx);
        ctx->current.playlist.actual->i = last->index;
}

static void
pane_right(player_context *ctx)
{
        if (ctx->pane == PANE_PLAYLISTS)
                choose(ctx);
}

static void
pane_left(player_context *ctx)
{
        ctx->pane = PANE_PLAYLISTS;
}

static void
new_playlist(player_context *ctx)
{
        if (!create_playlist(ctx->lib))
                return;

        // Appending may have moved the playlist array.
        ctx->current.playlist.actual = NULL;
        ctx->current.playlist.i = ctx->lib->playlists.len-1;
        ctx->pane = PANE_PLAYLISTS;
        choose(ctx);
}

static void
edit_selected_playlist(player_context *ctx)
{
        size_t index = ctx->current.playlist.i;
        playlist *pl;
        size_t count, selected;
        histent *entry;

        if (index >= ctx->lib->playlists.len)
                return;
        if (ctx->pane == PANE_PLAYLISTS) {
                choose(ctx);
                draw_player(ctx);
        }
        pl = ctx->current.playlist.actual;
        count = pl->tracks.len;
        selected = pl->i;
        edit_playlist(ctx->lib, pl);
        if (count == pl->tracks.len)
                return;
        if (ctx->history.len && ctx->history.data[ctx->history.len-1].playlist_index == index)
                array_free(ctx->shuffle);
        if (count < pl->tracks.len)
                return;

        // A removed track can finish playing. Its successor moves into its slot.
        for (size_t i = 0; i < ctx->history.len; ++i) {
                entry = &ctx->history.data[i];
                if (entry->playlist_index != index)
                        continue;
                if (entry->index == selected)
                        entry->removed = 1;
                else if (entry->index > selected)
                        --entry->index;
        }
}

static void
remove_selected_playlist(player_context *ctx)
{
        size_t index = ctx->current.playlist.i;
        size_t count;
        histent *entry;

        if (!remove_playlist(ctx->lib, index))
                return;

        // Keep played tracks in history without linking them to a different playlist.
        for (size_t i = 0; i < ctx->history.len; ++i) {
                entry = &ctx->history.data[i];
                if (entry->playlist_index == index)
                        entry->playlist_index = SIZE_MAX;
                else if (entry->playlist_index != SIZE_MAX && entry->playlist_index > index)
                        --entry->playlist_index;
        }
        if (ctx->history.len && ctx->history.data[ctx->history.len-1].playlist_index == SIZE_MAX)
                array_free(ctx->shuffle);

        count = ctx->lib->playlists.len;
        if (index == count && index)
                --index;
        ctx->current.playlist.i = index;
        ctx->current.playlist.actual = count ? &ctx->lib->playlists.data[index] : NULL;
        ctx->scroll.tracks = 0;
        ctx->pane = PANE_PLAYLISTS;
}

static void
perform_command(player_context *ctx,
                const char     *inp)
{
        char *target;
        const char *prompt;

        if (!strcmp(inp, COMMAND_NEW))
                prompt = "/new ";
        else if (!strcmp(inp, COMMAND_EDIT))
                prompt = "/edit ";
        else if (!strcmp(inp, COMMAND_REMOVE))
                prompt = "/remove ";
        else
                return;
        target = input_in_minibuffer(prompt, 1, get_commands(COMMANDS_CONTEXT_PLAYER_TARGET));
        if (!target)
                return;
        if (!strcmp(target, COMMAND_PLAYLIST)) {
                if (!strcmp(inp, COMMAND_NEW))
                        new_playlist(ctx);
                else if (!strcmp(inp, COMMAND_EDIT))
                        edit_selected_playlist(ctx);
                else
                        remove_selected_playlist(ctx);
        }
        free(target);
}

int
player_input(player_context *ctx)
{
        char ch;

        switch (get_input(&ch)) {
        case INPUT_TYPE_NORMAL: {
                if (ch == 'q')
                        return 0;
                else if (ch == ' ')
                        player_toggle_playback(ctx);
                else if (ch == 'a')
                        cycle_mode(ctx);
                else if (ch == 'z')
                        jump_to_playing(ctx);
                else if ((ch == 'g' || ch == 'G') && ctx->pane == PANE_TRACKS) {
                        playlist *pl = ctx->current.playlist.actual;

                        if (pl && pl->tracks.len)
                                pl->i = ch == 'g' ? 0 : pl->tracks.len-1;
                }
                else if (ch == ',' || ch == '<')
                        previous_track(ctx);
                else if (ch == '.' || ch == '>')
                        next_track(ctx);
                else if (ch == 'j')
                        down(ctx);
                else if (ch == 'k')
                        up(ctx);
                else if (ENTER(ch))
                        choose(ctx);
                else if (ch == 'l')
                        pane_right(ctx);
                else if (ch == 'h')
                        pane_left(ctx);
                else if (ch == '-')
                        set_volume(ctx, ctx->volume-VOLUME_STEP);
                else if (ch == '+' || ch == '=')
                        set_volume(ctx, ctx->volume+VOLUME_STEP);
                else if (ch == '/') {
                        char *inp;

                        if (!(inp = input_in_minibuffer("/ ", 1, get_commands(COMMANDS_CONTEXT_PLAYER))))
                                break;

                        perform_command(ctx, inp);

                        free(inp);
                }
        } break;
        case INPUT_TYPE_ARROW: {
                if (ch == UP_ARROW)
                        up(ctx);
                else if (ch == DOWN_ARROW)
                        down(ctx);
                else if (ch == RIGHT_ARROW)
                        pane_right(ctx);
                else if (ch == LEFT_ARROW)
                        pane_left(ctx);
        } break;
        case INPUT_TYPE_SHIFT_ARROW: {
                if (ch == UP_ARROW)
                        next_track(ctx);
                else if (ch == DOWN_ARROW)
                        previous_track(ctx);
                else if (ch == RIGHT_ARROW)
                        seek_relative(&ctx->audio, 5.f);
                else if (ch == LEFT_ARROW)
                        seek_relative(&ctx->audio, -5.f);
        } break;
        case INPUT_TYPE_ALT: {
                if (ch == 'f')
                        seek_relative(&ctx->audio, 5.f);
                else if (ch == 'b')
                        seek_relative(&ctx->audio, -5.f);
        } break;
        case INPUT_TYPE_CTRL: {
                if (ch == CTRL_N)
                        down(ctx);
                else if (ch == CTRL_P)
                        up(ctx);
                else if (ch == CTRL_F)
                        pane_right(ctx);
                else if (ch == CTRL_B)
                        pane_left(ctx);
        } break;
        default:
                break;
        }

        return 1;
}

player_context *
player_alloc(library *lib)
{
        player_context *ctx;
        ma_engine_config config = ma_engine_config_init();

        ctx = calloc(1, sizeof(*ctx));
        if (!ctx)
                return NULL;
        ctx->lib = lib;
        ctx->state = STATE_PLAYLIST_OPEN;
        ctx->pane = PANE_PLAYLISTS;
        ctx->current.track.id = -1;
        atomic_init(&ctx->vis.level, 0);

        config.channels = 2;
        config.onProcess = capture_level;
        config.pProcessUserData = &ctx->vis;

        if (ma_engine_init(&config, &ctx->audio.engine) != MA_SUCCESS) {
                free(ctx);
                return NULL;
        }

        if (!set_volume(ctx, VOLUME_DEFAULT)) {
                ma_engine_uninit(&ctx->audio.engine);
                free(ctx);
                return NULL;
        }

        return ctx;
}

void
player_destroy(player_context *ctx)
{
        if (!ctx)
                return;
        if (ctx->audio.current)
                ma_sound_uninit(&ctx->audio.sound);
        ma_engine_uninit(&ctx->audio.engine);
        array_free(ctx->history);
        array_free(ctx->shuffle);
        free(ctx);
}

void
player_toggle_playback(player_context *ctx)
{
        if (ctx)
                toggle_playback(&ctx->audio);
}

int
player_is_playing(const player_context *ctx)
{
        return ctx && ctx->audio.current && ma_sound_is_playing(&ctx->audio.sound);
}

int
player_is_paused(const player_context *ctx)
{
        return ctx && ctx->audio.current && !player_is_playing(ctx) &&
               !ma_sound_at_end(&ctx->audio.sound);
}

void
draw_menu_visualizer(player_context *ctx)
{
        size_t w = g_config.term.w;
        size_t h = g_config.term.h;

        if (w && h >= 2)
                draw_visualizer(ctx, (vec4){0, 0, w-1, h-2});
}

void
draw_player(player_context *ctx)
{
        draw_borders(ctx);
        draw_playlists(ctx);
        draw_tracks(ctx);
        if ((ctx->state & STATE_TRACK_INFO_OPEN) && g_config.term.w >= 8)
                draw_visualizer(ctx, pane_dims(ctx, PANE_VISUALIZER));
        draw_history(ctx);
        draw_info(ctx);
        FLUSH;
}
