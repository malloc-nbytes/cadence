#include "global.h"
#include "term.h"
#include "input.h"
#include "commands.h"
#include "paths.h"
#include "library.h"
#include "player.h"

#include <stdio.h>
#include <stdlib.h>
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

int
main(void)
{
        if (!init())
                return 1;
        atexit(cleanup);

        library lib = {0};
        init_library(&lib);

        run_player(&lib);
        getchar();

        library_destroy(&lib);

        return 0;
}
