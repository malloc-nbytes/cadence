#include "miniaudio.h"
#include "player.h"
#include "term.h"
#include "global.h"

#include <assert.h>
#include <stdio.h>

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
        playlist *current;
} player_context;

typedef struct {
        size_t x0;
        size_t y0;
        size_t x1;
        size_t y1;
} vec4;

static vec4
border_info(const player_context *ctx)
{
        size_t w, h;

        w = g_config.term.w;
        h = g_config.term.h;

        if ((ctx->state & STATE_NONE) || !ctx->state)
                return (vec4) { .x0 = 2, .y0 = 1, .x1 = w-2, .y1 = h-1, };

        assert(!"unhandled state");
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

        if (none) {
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
        }

        FLUSH;
}

static void
draw_playlists(const player_context *ctx)
{
        size_t w, h;
        size_t draw_end;
        const playlist_ar *playlists;
        vec4 v;

        w = g_config.term.w;
        h = g_config.term.h;
        draw_end = ctx->state & STATE_TRACKS_OPEN ? w/2 : w;
        playlists = &ctx->lib->playlists;
        v = border_info(ctx);

        gotoxy(v.x0, v.y0);

        for (size_t i = 0; i < playlists->len; ++i) {
                const str *name;
                size_t n;

                name = &playlists->data[i].name;
                n = name->len;

                if (n >= draw_end)
                        printf("%.*s...", (int)(draw_end-n-4), name->chars);
                else
                        printf("%s", playlists->data[i].name.chars);

                gotoxy(v.x0, v.y0+i+1);
        }

        FLUSH;
}

void
run_player(library *lib)
{
        player_context ctx = (player_context) {
                .lib = lib,
                .state = STATE_NONE,
                .current = NULL,
        };

        while (1) {
                draw_borders(&ctx);
                draw_playlists(&ctx);

                break;
        }
}
