#ifndef AUDIO_H_INCLUDED
#define AUDIO_H_INCLUDED

#include "miniaudio.h"
#include "library.h"

typedef struct {
        ma_engine engine;
        ma_sound sound;
        const track *current;
        float duration;
} playback;

void toggle_playback(playback *audio);
float track_duration(const playback *audio);
float track_position(const playback *audio);
int seek_relative(playback *audio, float offset);

#endif // AUDIO_H_INCLUDED
