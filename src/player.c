#include "miniaudio.h"
#include "player.h"
#include "term.h"
#include "global.h"
#include "colors.h"
#include "audio.h"

#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <poll.h>
#include <unistd.h>
#include <string.h>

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
        playlist *pl;
        size_t pidx;
} histent;

ARRAY_DEFINE(histent, histent_ar);

typedef struct {
        library *lib;
        player_state state;
        pane_t pane;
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
} player_context;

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
        size_t w, h;

        w = g_config.term.w;
        h = g_config.term.h;

        if ((ctx->state & STATE_NONE) || !ctx->state)
                return (vec4) { .x0 = 2, .y0 = 1, .x1 = w-2, .y1 = h-1, };

        if (pane == PANE_PLAYLISTS) {
                if (!(ctx->state & STATE_TRACKS_OPEN))
                        return (vec4) { .x0 = 2, .y0 = 1, .x1 = w-2, .y1 = h-1, };
                else if (ctx->state & STATE_TRACKS_OPEN)
                        return (vec4) { .x0 = 2, .y0 = 1, .x1 = (w-2)/2, .y1 = h-1, };
                assert(!"unhandled state");
        }

        if (pane == PANE_TRACKS) {
                if (!(ctx->state & STATE_PLAYLIST_OPEN))
                        return (vec4) { .x0 = 2, .y0 = 1, .x1 = w-2, .y1 = h-1, };
                else if (ctx->state & STATE_PLAYLIST_OPEN)
                        return (vec4) { .x0 = w/2 + 2, .y0 = 1, .x1 = w-2, .y1 = h-1 };
                assert(!"unhandled state");
        }

        if (pane == PANE_VISUALIZER) {
                // Can only be opened if everything else is opened, so no checking needed.
                return (vec4) { .x0 = 2, .y0 = h/2 + 1, .x1 = w/2 - 2, .y1 = h-1 };
        }

        if (pane == PANE_HISTORY) {
                // Can only be opened if everything else is opened, so no checking needed.
                return (vec4) { .x0 = w/2 + 2, .y0 = h/2 + 1, .x1 = w/2 + (w/2/2) - 2, .y1 = h-1 };
        }

        if (pane == PANE_INFO) {
                // Can only be opened if everything else is opened, so no checking needed.
                return (vec4) { .x0 = w/2 + (w/2/2) + 2, .y0 = h/2 + 1, .x1 = w-2, .y1 = h-1 };
        }

        assert(!"unhandled pane");
}

static int
play_track(player_context *ctx,
           const track    *trak)
{
        ma_result result;

        if (ctx->audio.current) {
                ma_sound_uninit(&ctx->audio.sound);
                ctx->audio.current = NULL;
        }

        result = ma_sound_init_from_file(&ctx->audio.engine,
                                         trak->path.chars,
                                         MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION,
                                         NULL,
                                         NULL,
                                         &ctx->audio.sound);

        if (result != MA_SUCCESS)
                return 0;

        result = ma_sound_start(&ctx->audio.sound);
        if (result != MA_SUCCESS) {
                ma_sound_uninit(&ctx->audio.sound);
                return 0;
        }

        ctx->audio.current = trak;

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
        static int8_t i = 0;

        if (i < 10)
                printf(" %c", spinner[0]);
        else if (i < 20)
                printf(" %c", spinner[1]);
        else if (i < 30)
                printf(" %c", spinner[2]);
        else if (i < 40)
                printf(" %c", spinner[3]);
        else
                i = -1;
        ++i;
}

static void
draw_tracks(const player_context *ctx)
{
        vec4 v;
        const playlist *pl;
        size_t n;

        if (!(ctx->state & STATE_TRACKS_OPEN))
                return;

        assert(ctx->current.playlist.actual);

        v = pane_dims(ctx, PANE_TRACKS);
        pl = ctx->current.playlist.actual;
        n = pl->tracks.len;

        if (ctx->pane != PANE_TRACKS)
                printf(GRAY);

        for (size_t i = 0; i < n; ++i) {
                const track *trak;

                trak = ctx->current.playlist.actual->tracks.data[i];

                gotoxy(v.x0, v.y0+i);

                if (i == pl->i)
                        printf(INVERT);

                if (trak->id == ctx->current.track.id)
                        printf(YELLOW BOLD);

                printf("%s", trak->title.chars);

                if (i == pl->i || trak->id == ctx->current.track.id) {
                        printf(RESET);
                        if (ctx->pane != PANE_TRACKS)
                                printf(GRAY);
                }
        }

        if (ctx->pane != PANE_TRACKS)
                printf(RESET);
}

static void
draw_playlists(const player_context *ctx)
{
        size_t w;
        size_t draw_end;
        const playlist_ar *playlists;
        vec4 v;

        if (!(ctx->state & STATE_PLAYLIST_OPEN))
                return;

        w = g_config.term.w;
        draw_end = ctx->state & STATE_TRACKS_OPEN ? w/2 : w;
        playlists = &ctx->lib->playlists;
        v = pane_dims(ctx, PANE_PLAYLISTS);

        if (ctx->pane != PANE_PLAYLISTS)
                printf(GRAY);

        for (size_t i = 0; i < playlists->len; ++i) {
                const str *name;
                size_t n;

                name = &playlists->data[i].name;
                n = name->len;

                gotoxy(v.x0, v.y0+i);

                if (i == ctx->current.playlist.i)
                        printf(INVERT);

                if (n >= draw_end)
                        printf("%.*s...", (int)(draw_end-n-4), name->chars);
                else
                        printf("%s", playlists->data[i].name.chars);

                if (i == ctx->current.playlist.i) {
                        printf(RESET);
                        if (ctx->pane != PANE_PLAYLISTS)
                                printf(GRAY);
                }
        }

        if (ctx->pane != PANE_PLAYLISTS)
                printf(RESET);
}

static void
draw_visualizer(const player_context *ctx)
{
        (void)ctx;
        assert(!"unimplemented");
}

static void
draw_history(const player_context *ctx)
{
        vec4 v;
        size_t n;

        v = pane_dims(ctx, PANE_HISTORY);
        n = ctx->history.len;

        clear_pane(ctx, PANE_HISTORY);

        for (size_t i = 0; i < n; ++i) {
                const track *t;

                t = ctx->history.data[i].track;

                gotoxy(v.x0, v.y0+i);

                if (i == n-1) printf(INVERT);

                printf("> %s", t->title.chars);

                if (i == n-1) {
                        printf(RESET);
                        draw_spinner();
                }
        }
}

static void
draw_info(const player_context *ctx)
{
        vec4 v;
        const track *t;
        const char *title;
        const char *artist;
        const char *genre;
        const char *path;
        track_id id;

        static const size_t PATH_TXT_PADDING = 4; // strlen("Path")
        static const size_t ELLIPSIS_PADDING = 3; // strlen("...")

        if (!(ctx->state & STATE_TRACK_INFO_OPEN))
                return;

        v = pane_dims(ctx, PANE_INFO);
        t = ctx->current.track.actual;

        assert(t);

        title = t->title.len > 0   ? t->title.chars  : "<unknown>";
        artist = t->artist.len > 0 ? t->artist.chars : "<unknown>";
        genre = t->genre.len > 0   ? t->genre.chars  : "<unknown>";
        path = t->path.len > 0     ? t->path.chars   : "<unknown>";
        id = t->id;

        gotoxy(v.x0, v.y0);

        printf("Title: %s", title);   gotoxy(v.x0, v.y0+1);
        printf("Artist: %s", artist); gotoxy(v.x0, v.y0+2);
        printf("Genre: %s", genre);   gotoxy(v.x0, v.y0+3);
        if (v.x0 + t->path.len > v.x1)
                printf("Path: %.*s...", (int)(v.x1-v.x0 - PATH_TXT_PADDING - ELLIPSIS_PADDING - 1), path);
        else
                printf("Path: %s", path);
        gotoxy(v.x0, v.y0+4);
        printf("ID: %d", (int)id);
}

static void
down(player_context *ctx)
{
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
choose(player_context *ctx)
{
        if (ctx->pane == PANE_PLAYLISTS) {
                clear_pane(ctx, PANE_TRACKS);
                ctx->state |= STATE_TRACKS_OPEN;
                ctx->pane = PANE_TRACKS;
                ctx->current.playlist.actual = &ctx->lib->playlists.data[ctx->current.playlist.i];
        } else if (ctx->pane == PANE_TRACKS) {
                const playlist *pl;
                track *trak;

                clear_pane(ctx, PANE_INFO);

                pl = ctx->current.playlist.actual;

                if (!pl || pl->i >= pl->tracks.len)
                        return;

                trak = pl->tracks.data[pl->i];

                ctx->current.track.id = trak->id;
                ctx->current.track.actual = trak;

                ctx->state |= STATE_TRACK_INFO_OPEN;

                array_append(ctx->history, ((histent) {
                        .track = trak,
                        .pl = ctx->current.playlist.actual,
                        .pidx = ctx->current.playlist.i,
                }));

                if (!play_track(ctx, trak))
                        return; // TODO: error here
        }
}

static void
pane_right(player_context *ctx)
{
        /* if (ctx->state != (STATE_PLAYLIST_OPEN | STATE_TRACKS_OPEN)) */
        /*         return; */

        if (ctx->pane == PANE_PLAYLISTS)
                choose(ctx);

        ctx->pane = PANE_TRACKS;
}

static void
pane_left(player_context *ctx)
{
        /* if (ctx->state != (STATE_PLAYLIST_OPEN | STATE_TRACKS_OPEN)) */
        /*         return; */

        ctx->pane = PANE_PLAYLISTS;
}

static int
process_input(player_context *ctx)
{
        char ch;

        switch (get_input(&ch)) {
        case INPUT_TYPE_NORMAL: {
                if (ch == 'q')
                        return 0;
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

void
run_player(library *lib)
{
        player_context ctx = (player_context) {
                .lib = lib,
                .state = STATE_PLAYLIST_OPEN,
                .pane = PANE_PLAYLISTS,
                .current = {
                        .playlist = {
                                .i = 0,
                                .actual = NULL,
                        },
                        .track = {
                                .id = -1,
                                .actual = NULL,
                        },
                },
                .history = array_empty(),
                .audio = (playback) {
                        .engine = (ma_engine) {},
                        .sound = (ma_sound) {},
                        .current = NULL,
                        .duration = 0.f,
                },
        };

        struct pollfd pfd = {
                .fd = STDIN_FILENO,
                .events = POLLIN,
        };

        ma_engine_init(NULL, &ctx.audio.engine);

        while (1) {
                draw_borders(&ctx);
                draw_playlists(&ctx);
                draw_tracks(&ctx);
                //draw_visualizer(&ctx);
                draw_history(&ctx);
                draw_info(&ctx);

                FLUSH;

                if (poll(&pfd, 1, 16) > 0 && (pfd.revents && POLLIN)) {
                        if (!process_input(&ctx))
                                break;
                }
        }

        ma_engine_uninit(&ctx.audio.engine);
}
