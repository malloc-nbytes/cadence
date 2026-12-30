#ifndef COMMANDS_H_INCLUDED
#define COMMANDS_H_INCLUDED

#include "array.h"

#define COMMAND_TRACKS    "tracks"
#define COMMAND_PLAYLISTS "playlists"
#define COMMAND_QUIT      "quit"
#define COMMAND_NEW       "new"
#define COMMAND_PLAYLIST "playlist"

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

#define COMMANDS_PLAYER_CPL { \
        COMMAND_QUIT, \
        COMMAND_NEW, \
        NULL, \
}

#define COMMANDS_PLAYER_NEW_CPL { \
        COMMAND_PLAYLIST, \
        NULL, \
}

typedef enum {
        COMMANDS_CONTEXT_MAIN_MENU = 0,
        COMMANDS_CONTEXT_PLAYER,
        COMMANDS_CONTEXT_PLAYER_NEW,
} commands_context;

ccstr_ar *get_commands(commands_context ctx);

#endif // COMMANDS_H_INCLUDED
