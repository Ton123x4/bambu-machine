// This implementation is based on my internal project.
// Some modifications were applied to follow this project architecture specification.

#pragma once

#include "window.h"

#include <cstdint>
#include <string>

#define BAMBU_INITIAL_FOREGROUND 255
#define BAMBU_INITIAL_BACKGROUND 0
#define BAMBU_INITIAL_POSITION 1

namespace Bambu
{
    typedef struct Terminal *TerminalRef;

    enum struct ControlCode {
        INVALID_COMMAND,
        CONFIRM_COMMAND,
        RESET_COLORS,
        RESET_FOREGROUND,
        RESET_BACKGROUND,
        APPLY_FOREGROUND,
        APPLY_BACKGROUND,
        INVERT_COLORS,
        SHOW_CURSOR,
        HIDE_CURSOR,
        MOVE_CURSOR,
        MOVE_CURSOR_UP,
        MOVE_CURSOR_DOWN,
        MOVE_CURSOR_LEFT,
        MOVE_CURSOR_RIGHT,
        ERASE_LINE,
        ERASE_SCREEN,
        CLEAR_LINE,
        CLEAR_SCREEN,
        STORE_CURSOR,
        RESTORE_CURSOR,
        RESET_CURSOR
    };

    TerminalRef TerminalCreate(WindowRef window_ptr, const std::string& font_file);

    WindowRef TerminalGetWindow(TerminalRef self);

    void TerminalDestroy(TerminalRef self);

    void TerminalSetForeground(TerminalRef self, uint8_t color_id);

    void TerminalSetBackground(TerminalRef self, uint8_t color_id);

    void TerminalInvertColors(TerminalRef self);

    void TerminalResetColors(TerminalRef self);

    void TerminalEnableCursor(TerminalRef self, bool value);

    void TerminalMoveCursor(TerminalRef self, int line, int column);

    void TerminalMoveCursorUp(TerminalRef self, int value);

    void TerminalMoveCursorDown(TerminalRef self, int value);

    void TerminalMoveCursorLeft(TerminalRef self, int value);

    void TerminalMoveCursorRight(TerminalRef self, int value);

    void TerminalStoreCursor(TerminalRef self);

    void TerminalRestoreCursor(TerminalRef self);

    void TerminalResetCursor(TerminalRef self);

    void TerminalNextLine(TerminalRef self);

    void TerminalNextspace(TerminalRef self);

    void TerminalBackspace(TerminalRef self);

    void TerminalTabulation(TerminalRef self);

    void TerminalCarriageReturn(TerminalRef self);

    void TerminalEmitBeep(TerminalRef self);

    void TerminalScrollScreen(TerminalRef self);

    void TerminalClearScreen(TerminalRef self);

    void TerminalEraseLine(TerminalRef self, bool erase_all);

    void TerminalEraseScreen(TerminalRef self, bool erase_all);

    void TerminalRenderCursor(TerminalRef self, bool force_render);

    void TerminalUpdateScreen(TerminalRef self, bool force_render = true);

    void TerminalUpdateState(TerminalRef self, bool force_render = true);

    void TerminalEscape(TerminalRef self, ControlCode code_id, char arg_1, char arg_2);

    void TerminalType(TerminalRef self, short byte);

    void TerminalPrint(TerminalRef self, const char* string, int length);

    void TerminalPrint(TerminalRef self, const std::string& string);

    void TerminalPrintLine(TerminalRef self, const std::string& string);
}
