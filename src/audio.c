#include "audio.h"

void
toggle_playback(playback *audio)
{
        if (!audio->current)
                return;

        if (ma_sound_is_playing(&audio->sound))
                ma_sound_stop(&audio->sound);
        else
                ma_sound_start(&audio->sound);
}

float
track_duration(const playback *audio)
{
        float secs;

        if (!audio->current)
                return 0.f;

        if (ma_sound_get_length_in_seconds(&audio->sound, &secs) != MA_SUCCESS)
                return 0.f;

        return secs;
}

float
track_position(const playback *audio)
{
        float secs;

        if (!audio->current)
                return 0.f;

        if (ma_sound_get_cursor_in_seconds(&audio->sound, &secs) != MA_SUCCESS)
                return 0.f;

        return secs;
}

int
seek_relative(playback *audio, float offset)
{
        float pos;

        if (!audio->current)
                return 0;

        if (ma_sound_get_cursor_in_seconds(&audio->sound, &pos) != MA_SUCCESS)
                return 0;

        pos += offset;

        if (pos < 0.f)
                pos = 0.f;
        if (audio->duration > 0.f && pos > audio->duration)
                pos = audio->duration;

        return ma_sound_seek_to_second(&audio->sound, pos) == MA_SUCCESS;
}
