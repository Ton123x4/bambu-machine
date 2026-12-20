#pragma once

namespace Bambu
{
    enum struct InterruptCode {
        TERMINAL_TYPE,
        TERMINAL_PRINT,
        TERMINAL_PRINTN,
        TERMINAL_CURSOR,
        TERMINAL_SCROLL,
        TERMINAL_CONTROL,
        TERMINAL_UPDATE,
        TERMINAL_TITLE,
        TERMINAL_CYCLES,
        TERMINAL_SHUTDOWN,

        SCREEN_SET_FORMAT,
        SCREEN_SET_OPACITY,
        SCREEN_SET_IGNORE,
        SCREEN_SET_SCALE,
        SCREEN_SET_DEFAULT,
        SCREEN_PLOT_PIXEL,
        SCREEN_DRAW_TEXTURE,
        SCREEN_CLEAR,
        SCREEN_SCANLINE,
        SCREEN_RENDER,
        SCREEN_PRESENT,

        AUDIO_PAUSE,
        AUDIO_RESUME,
        AUDIO_VOLUME,
        AUDIO_FLUSH,
        AUDIO_CLEAR,
        AUDIO_BEEP,
        AUDIO_MELODY,
        AUDIO_STREAM,

        INPUT_UPDATE,
        INPUT_GET_INPUT,
        INPUT_GET_CHAR,
        INPUT_CHECK_INPUT,
        INPUT_CHECK_CHAR,

        REGISTRY_FETCH,
        REGISTRY_READ,
        REGISTRY_UPDATE,
        REGISTRY_DELETE
    };
}
