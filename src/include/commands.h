#ifndef COMMANDS_H_INCLUDED
#define COMMANDS_H_INCLUDED

#include "array.h"

#define COMMAND_TRACKS    "tracks"
#define COMMAND_PLAYLISTS "playlists"
#define COMMAND_QUIT      "quit"

#define COMMANDS_CPL { \
        COMMAND_TRACKS, \
        COMMAND_PLAYLISTS, \
        COMMAND_QUIT, \
        NULL \
}

#define COMMANDS_MAIN_MENU_CPL { \
        COMMAND_TRACKS, \
        COMMAND_PLAYLISTS, \
        COMMAND_QUIT, \
        NULL \
}

typedef enum {
        COMMANDS_CONTEXT_MAIN_MENU = 0,
} commands_context;

ccstr_ar *get_commands(commands_context ctx);

#endif // COMMANDS_H_INCLUDED
