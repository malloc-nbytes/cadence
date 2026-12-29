#ifndef GLOBAL_H_INCLUDED
#define GLOBAL_H_INCLUDED

#include "miniaudio.h"

#include <termios.h>
#include <stddef.h>

extern struct {
        struct {
                size_t w;
                size_t h;
                struct termios old;
        } term;
        struct {
                ma_engine engine;
        } audio;
} g_config;

#endif // GLOBAL_H_INCLUDED
