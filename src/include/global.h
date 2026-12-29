#ifndef GLOBAL_H_INCLUDED
#define GLOBAL_H_INCLUDED

#include <termios.h>
#include <stddef.h>

extern struct {
        struct {
                size_t w;
                size_t h;
                struct termios old;
        } term;
} g_config;

#endif // GLOBAL_H_INCLUDED
