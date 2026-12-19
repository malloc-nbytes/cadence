#include "commands.h"
#include "array.h"

#include <stdlib.h>

static void
init_commands(ccstr_ar    *cmds,
              const char **values)
{
        for (size_t i = 0; values[i]; ++i)
                array_append(*cmds, values[i]);
}

ccstr_ar *
get_commands(commands_context ctx)
{
        static const char *main_menu_values[] = COMMANDS_MAIN_MENU_CPL;
        static ccstr_ar main_menu_cmds = array_empty();

        if (main_menu_cmds.len == 0)
                init_commands(&main_menu_cmds, main_menu_values);

        return ctx == COMMANDS_CONTEXT_MAIN_MENU
                ? &main_menu_cmds
                : NULL;
}
