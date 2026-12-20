#pragma once

#include <cstdint>
#include <string>

#define BAMBU_SCREEN_WIDTH 640
#define BAMBU_SCREEN_HEIGHT 480

#define BAMBU_WINDOW_WIDTH BAMBU_SCREEN_WIDTH * 1.5
#define BAMBU_WINDOW_HEIGHT BAMBU_SCREEN_HEIGHT * 1.5

#define BAMBU_SCREEN_INVALID_INDEX -1

namespace Bambu
{
    typedef struct Window Window, *WindowRef;

    enum struct InputCode {
        INPUT_NONE,
        INPUT_UNKNOWN,
        INPUT_SHUTDOWN,
        INPUT_EXCLUSIVE,
        INPUT_CHARACTER,
        INPUT_ESCAPE,
        INPUT_CONTROL,
        INPUT_SHIFT,
        INPUT_ALT,
        INPUT_TAB,
        INPUT_BACKSPACE,
        INPUT_RETURN,
        INPUT_UP,
        INPUT_DOWN,
        INPUT_LEFT,
        INPUT_RIGHT
    };

    WindowRef WindowCreate(const std::string& window_name, const std::string& window_id);

    void WindowMessage(const std::string& window_name, const std::string& message);

    void WindowDestroy(WindowRef self);

    // Graphics API

    bool WindowGraphicsInit(WindowRef self);

    void WindowGraphicsSetTitle(WindowRef self, const char* name);

    void WindowGraphicsSetFullScreen(WindowRef self, bool value);

    void WindowGraphicsSetScanline(WindowRef self, bool value);

    int WindowGraphicsCalculateIndex(WindowRef self, int x, int y);

    int* WindowGraphicsGetFrameBuffer(WindowRef self);

    void WindowGraphicsSetFormat(WindowRef self, int width, int height);

    void WindowGraphicsSetOpacity(WindowRef self, int color_id);

    void WindowGraphicsSetIgnore(WindowRef self, int color_id, bool activate);

    void WindowGraphicsSetScale(WindowRef self, int value);

    void WindowGraphicsSetDefault(WindowRef self);

    int WindowGraphicsCalculateSize(WindowRef self);

    void WindowGraphicsPlot(WindowRef self, int x, int y, int color_id);

    void WindowGraphicsPlot(WindowRef self, int x, int y, int color_id);

    void WindowGraphicsDraw(WindowRef self, int x, int y, uint8_t* buffer);

    void WindowGraphicsClear(WindowRef self, int x, int y, int color_id);

    void WindowGraphicsClear(WindowRef self, int color_id);

    void WindowGraphicsRender(WindowRef self);

    void WindowGraphicsCursor(WindowRef self, int x, int y);

    void WindowGraphicsPresent(WindowRef self);

    // Audio API

    bool WindowAudioInit(WindowRef self);

    void WindowAudioPause(WindowRef self);

    void WindowAudioResume(WindowRef self);

    void WindowAudioFlush(WindowRef self);

    void WindowAudioClear(WindowRef self);

    void WindowAudioVolume(WindowRef self, short volume);

    void WindowAudioStream(WindowRef self, const int16_t* buffer, int size);

    void WindowAudioEmitBeep(WindowRef self, int16_t frequency, int duration_ms);

    void WindowAudioEmitBeeps(WindowRef self, const int16_t* samples, int size, int duration_ms);

    void WindowAudioEmitMelody(WindowRef self, const int16_t* samples, const uint16_t* tempo, int size);

    // Input API

    void WindowInputUpdate(WindowRef self);

    void WindowInputClear(WindowRef self);

    InputCode WindowGetInput(WindowRef self);

    short WindowGetChar(WindowRef self);

    bool WindowCheckInput(WindowRef self, InputCode input_code);

    bool WindowCheckChar(WindowRef self, short character);
}
