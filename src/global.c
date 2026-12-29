#include "miniaudio.h"

#include <termios.h>
#include <stddef.h>

struct {
        struct {
                size_t w;
                size_t h;
                struct termios old;
        } term;
} g_config = {
        .term = {
                .w = 0,
                .h = 0,
                .old = {0},
        },
};
