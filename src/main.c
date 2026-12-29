#include "global.h"
#include "term.h"
#include "input.h"
#include "commands.h"
#include "paths.h"
#include "library.h"
#include "player.h"
#include "logos.h"

#include <errno.h>
#include <locale.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void
cleanup(void)
{
        (void)disable_raw_terminal(STDIN_FILENO, &g_config.term.old);
        term_exit_fullscrn();
        show_cursor();
        disable_bracketed_paste();
}

static int
init(void)
{
        setlocale(LC_CTYPE, "");
        if (!get_terminal_xy(&g_config.term.w, &g_config.term.h))
                return 0;

        if (!enable_raw_terminal(STDIN_FILENO, &g_config.term.old))
                return 0;

        clear_terminal();
        term_fullscrn();
        hide_cursor();
        enable_bracketed_paste();

        init_playlists_dir();

        return 1;
}

static void
draw_menu(player_context *player, int playing)
{
        static const char hint[] = "type / to enter a command, [p] for playlists, or [q] to quit";
        size_t w = g_config.term.w;
        size_t h = g_config.term.h;
        size_t rows = sizeof(CADENCE_LOGO) / sizeof(CADENCE_LOGO[0]);
        size_t width = 0;
        size_t y = h / 2;

        for (size_t i = 0; i < rows; ++i) {
                if (strlen(CADENCE_LOGO[i]) > width)
                        width = strlen(CADENCE_LOGO[i]);
        }

        if (playing && h >= 2) {
                draw_menu_visualizer(player);
                y = h-1;
        } else if (w >= width && h >= rows + 2) {
                y = (h - rows - 2) / 2;
                for (size_t i = 0; i < rows; ++i) {
                        gotoxy((w - width) / 2, y++);
                        fputs(CADENCE_LOGO[i], stdout);
                }
                ++y;
        } else if (w >= 7 && h >= 3) {
                gotoxy((w - 7) / 2, y - 1);
                fputs("CADENCE", stdout);
                ++y;
        }
        gotoxy(w > strlen(hint) ? (w - strlen(hint)) / 2 : 0, y);
        printf("%.*s", (int)w, hint);
        FLUSH;
}

static void
main_menu(void)
{
        library lib = {0};
        player_context *player = NULL;
        struct pollfd pfd = { .fd = STDIN_FILENO, .events = POLLIN };
        size_t w, h;
        int in_player = 0, redraw = 1, animated = 0;
        int playing, ready;
        char ch;
        char *command;
        int playlists;
        int quit;

        for (;;) {
                if (get_terminal_xy(&w, &h) && w >= 8 && h >= 3 && h < SIZE_MAX &&
                    (w != g_config.term.w || h != g_config.term.h)) {
                        g_config.term.w = w;
                        g_config.term.h = h;
                        redraw = 1;
                }
                playing = player_is_playing(player);
                if (redraw || (!in_player && animated != playing))
                        clear_terminal();
                if (in_player)
                        draw_player(player);
                else if (redraw || animated || playing)
                        draw_menu(player, playing);
                animated = playing;
                redraw = 0;

                ready = poll(&pfd, 1, in_player || playing ? 16 : 250);
                if (!ready || (ready < 0 && errno == EINTR))
                        continue;
                if (ready < 0 || !(pfd.revents & POLLIN))
                        break;
                if (in_player) {
                        in_player = player_input(player);
                        redraw = !in_player;
                        continue;
                }
                if (get_input(&ch) != INPUT_TYPE_NORMAL || (ch != '/' && ch != 'p' && ch != 'q'))
                        continue;

                if (ch == 'q') {
                        quit = 1;
                        playlists = 0;
                } else if (ch == 'p') {
                        quit = 0;
                        playlists = 1;
                } else {
                        command = input_in_minibuffer("/", 0, get_commands(COMMANDS_CONTEXT_MAIN_MENU));
                        playlists = command && strcmp(command, COMMAND_PLAYLISTS) == 0;
                        quit = command && strcmp(command, COMMAND_QUIT) == 0;
                        free(command);
                }

                if (quit)
                        break;
                if ((playlists || ch == 'p') && !player) {
                        player = player_create(&lib);
                        if (player)
                                init_library(&lib);
                }
                in_player = playlists && player;
                redraw = 1;
        }
        player_destroy(player);
        library_destroy(&lib);
}

int
main(void)
{
        if (!init())
                return 1;
        atexit(cleanup);

        main_menu();

        return 0;
}
