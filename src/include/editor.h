#ifndef EDITOR_H_INCLUDED
#define EDITOR_H_INCLUDED

#include "library.h"

int create_playlist(library *lib);
void edit_playlist(library *lib, playlist *pl);
int remove_playlist(library *lib, size_t index);

#endif // EDITOR_H_INCLUDED
