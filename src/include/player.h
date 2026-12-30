#ifndef PLAYER_H_INCLUDED
#define PLAYER_H_INCLUDED

#include "library.h"

typedef struct player_context player_context;

/* The library must outlive the player and its audio callback. */
player_context *player_create(library *lib);
void player_destroy(player_context *ctx);
void draw_player(player_context *ctx);
int player_input(player_context *ctx);
void player_toggle_playback(player_context *ctx);
int player_is_playing(const player_context *ctx);
int player_is_paused(const player_context *ctx);
void draw_menu_visualizer(player_context *ctx);

#endif // PLAYER_H_INCLUDED
