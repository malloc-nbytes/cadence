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

#define INCREMENT_TRACK_INDEX(ctx) \
        do { \
                if (!((ctx).lib->playlists.data[(ctx).playlist.i].i \
                      >= (ctx).lib->playlists.data[(ctx).playlist.i].tracks.len-1)) \
                        ++(ctx).lib->playlists.data[(ctx).playlist.i].i; \
        } while (0)

#define DECREMENT_TRACK_INDEX(ctx) \
        do { \
                if (!((ctx).lib->playlists.data[(ctx).playlist.i].i == 0)) \
                        --(ctx).lib->playlists.data[(ctx).playlist.i].i;  \
        } while (0)

#define INCREMENT_PLAYLIST_INDEX(ctx) \
        do { \
                if (!((ctx).playlist.i >= (ctx).lib->playlists.len-1))  \
                        ++(ctx).playlist.i; \
        } while (0)

#define DECREMENT_PLAYLIST_INDEX(ctx) \
        do { \
                if (!((ctx).playlist.i == 0)) \
                        --(ctx).playlist.i; \
        } while (0)

#define PANE_PLAYLISTS 1
#define PANE_TRACKS    2

typedef enum {
        STATE_NONE              = 1 << 0,
        STATE_PLAYLIST_OPEN     = 1 << 1,
        STATE_TRACKS_OPEN       = 1 << 2,
        STATE_TRACK_INFO_OPEN   = 1 << 3,
        STATE_OPTION_PANEL_OPEN = 1 << 4,
} player_state;

typedef struct {
        library *lib;
        player_state state;
        uint32_t pane;
        struct {
                size_t i;
                playlist *current;
        } playlist;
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
          uint32_t              pane)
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

        assert(!"unhandled state");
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
        int option_panel;

        w = g_config.term.w;
        h = g_config.term.h;

        none = (ctx->state & STATE_NONE) || !ctx->state;
        playlist_ = ctx->state & STATE_PLAYLIST_OPEN;
        tracks = ctx->state & STATE_TRACKS_OPEN;
        track_info = ctx->state & STATE_TRACK_INFO_OPEN;
        option_panel = ctx->state & STATE_OPTION_PANEL_OPEN;

        if (none || (playlist_ && !tracks && !track_info && !option_panel)) {
                gotoxy(0, 0); putchar('+');
                gotoxy(0, h); putchar('+');
                gotoxy(w, 0); putchar('+');
                gotoxy(w, h); putchar('+');

                gotoxy(1, 0);
                for (size_t i = 0; i < w-2; ++i)
                        putchar('-');
                gotoxy(1, h);
                for (size_t i = 0; i < w-2; ++i)
                        putchar('-');

                for (size_t i = 1; i < h; ++i) {
                        gotoxy(0, i);
                        putchar('|');
                        gotoxy(g_config.term.w-1, i);
                        putchar('|');
                }
        } else if (playlist_ && tracks) {
                gotoxy(0, 0); putchar('+');
                gotoxy(0, h); putchar('+');
                gotoxy(w, 0); putchar('+');
                gotoxy(w, h); putchar('+');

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
                        gotoxy(w/2, i);
                        putchar('|');
                }
        }

        FLUSH;
}

static void
clear_pane(const player_context *ctx,
           uint32_t              pane)
{
        vec4 v;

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
        } else {
                assert(!"unknown pane");
        }

        FLUSH;
}

static void
draw_tracks(const player_context *ctx)
{
        vec4 v;
        const playlist *pl;
        size_t n;

        if (!(ctx->state & STATE_TRACKS_OPEN))
                return;

        assert(ctx->playlist.current);

        v = pane_dims(ctx, PANE_TRACKS);
        pl = ctx->playlist.current;
        n = pl->tracks.len;

        if (ctx->pane != PANE_TRACKS)
                printf(GRAY);

        for (size_t i = 0; i < n; ++i) {
                const track *trak;

                trak = ctx->playlist.current->tracks.data[i];

                gotoxy(v.x0, v.y0+i);

                if (i == pl->i)
                        printf(INVERT);

                printf("%s", trak->title.chars);

                if (i == pl->i) {
                        printf(RESET);
                        if (ctx->pane != PANE_TRACKS)
                                printf(GRAY);
                }
        }

        if (ctx->pane != PANE_TRACKS)
                printf(RESET);

        FLUSH;
}

static void
draw_playlists(const player_context *ctx)
{
        size_t w, h;
        size_t draw_end;
        const playlist_ar *playlists;
        vec4 v;

        if (!(ctx->state & STATE_PLAYLIST_OPEN))
                return;

        (void)h;
        w = g_config.term.w;
        h = g_config.term.h;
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

                if (i == ctx->playlist.i)
                        printf(INVERT);

                if (n >= draw_end)
                        printf("%.*s...", (int)(draw_end-n-4), name->chars);
                else
                        printf("%s", playlists->data[i].name.chars);

                if (i == ctx->playlist.i) {
                        printf(RESET);
                        if (ctx->pane != PANE_PLAYLISTS)
                                printf(GRAY);
                }
        }

        if (ctx->pane != PANE_PLAYLISTS)
                printf(RESET);

        FLUSH;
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
                ctx->playlist.current = &ctx->lib->playlists.data[ctx->playlist.i];
        } else if (ctx->pane == PANE_TRACKS) {
                const playlist *pl;
                const track *trak;

                pl = ctx->playlist.current;

                if (!pl || pl->i >= pl->tracks.len)
                        return;

                trak = pl->tracks.data[pl->i];

                if (!play_track(ctx, trak))
                        return; // TODO: error here
        }
}

static void
pane_right(player_context *ctx)
{
        if (ctx->state != (STATE_PLAYLIST_OPEN | STATE_TRACKS_OPEN))
                return;

        ctx->pane = PANE_TRACKS;
}

static void
pane_left(player_context *ctx)
{
        if (ctx->state != (STATE_PLAYLIST_OPEN | STATE_TRACKS_OPEN))
                return;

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
                .playlist = {
                        .i = 0,
                        .current = NULL,
                },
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

                if (poll(&pfd, 1, 16) > 0 && (pfd.revents && POLLIN)) {
                        if (!process_input(&ctx))
                                break;
                }
        }

        ma_engine_uninit(&ctx.audio.engine);
}
