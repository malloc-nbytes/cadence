#include "global.h"
#include "term.h"
#include "input.h"
#include "commands.h"
#include "paths.h"
#include "library.h"
#include "player.h"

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
draw_menu(void)
{
        static const char *const logo[] = {
                " ####    ###   ####   #####  #   #   ####  #####",
                "#       #   #  #   #  #      ##  #  #      #",
                "#       #####  #   #  ####   # # #  #      ####",
                "#       #   #  #   #  #      #  ##  #      #",
                " ####   #   #  ####   #####  #   #   ####  #####",
        };
        static const char hint[] = "type / to enter a command";
        size_t w = g_config.term.w;
        size_t h = g_config.term.h;
        size_t rows = sizeof(logo) / sizeof(logo[0]);
        size_t width = strlen(logo[0]);
        size_t y = h / 2;

        clear_terminal();
        if (w >= width && h >= rows + 2) {
                y = (h - rows - 2) / 2;
                for (size_t i = 0; i < rows; ++i) {
                        gotoxy((w - width) / 2, y++);
                        fputs(logo[i], stdout);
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
        char ch;
        char *command;
        int playlists;
        int quit;

        draw_menu();
        for (;;) {
                library lib = {0};

                if (get_input(&ch) != INPUT_TYPE_NORMAL || (ch != '/'))
                        continue;

                command = input_in_minibuffer("/", 0, get_commands(COMMANDS_CONTEXT_MAIN_MENU));
                playlists = command && strcmp(command, COMMAND_PLAYLISTS) == 0;
                quit = command && strcmp(command, COMMAND_QUIT) == 0;
                free(command);
                if (playlists) {
                        clear_terminal();
                        init_library(&lib);
                        run_player(&lib);
                        library_destroy(&lib);
                }
                else if (quit)
                        return;

                draw_menu();
        }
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
