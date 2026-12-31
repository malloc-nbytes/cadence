#include "commands.h"
#include "array.h"

#include <stdlib.h>

static inline void
init_commands(ccstr_ar    *cmds,
              const char **values)
{
        for (size_t i = 0; values[i]; ++i)
                array_append(*cmds, values[i]);
}

ccstr_ar *
get_commands(commands_context ctx)
{
        static const char *main_menu_values[]  = COMMANDS_MAIN_MENU_CPL;
        static const char *player_values[]     = COMMANDS_PLAYER_CPL;
        static const char *target_values[]     = COMMANDS_PLAYER_TARGET_CPL;
        static ccstr_ar    main_menu_cmds      = array_empty();
        static ccstr_ar    player_cmds         = array_empty();
        static ccstr_ar    targets             = array_empty();

        if (main_menu_cmds.len == 0)
                init_commands(&main_menu_cmds, main_menu_values);
        if (player_cmds.len == 0)
                init_commands(&player_cmds, player_values);
        if (targets.len == 0)
                init_commands(&targets, target_values);

        return ctx == COMMANDS_CONTEXT_MAIN_MENU
                ? &main_menu_cmds
                : ctx == COMMANDS_CONTEXT_PLAYER
                ? &player_cmds
                : ctx == COMMANDS_CONTEXT_PLAYER_TARGET
                ? &targets
                : NULL;
}
