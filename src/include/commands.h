#ifndef COMMANDS_H_INCLUDED
#define COMMANDS_H_INCLUDED

#include "array.h"

#define COMMAND_TRACKS    "tracks"
#define COMMAND_PLAYLISTS "playlists"
#define COMMAND_QUIT      "quit"
#define COMMAND_NEW       "new"
#define COMMAND_PLAYLIST  "playlist"
#define COMMAND_EDIT      "edit"
#define COMMAND_REMOVE    "remove"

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
        COMMAND_EDIT, \
        COMMAND_REMOVE, \
        NULL, \
}

#define COMMANDS_PLAYER_TARGET_CPL { \
        COMMAND_PLAYLIST, \
        NULL, \
}

typedef enum {
        COMMANDS_CONTEXT_MAIN_MENU = 0,
        COMMANDS_CONTEXT_PLAYER,
        COMMANDS_CONTEXT_PLAYER_TARGET,
} commands_context;

ccstr_ar *get_commands(commands_context ctx);

#endif // COMMANDS_H_INCLUDED
