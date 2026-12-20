// This implementation is based on my internal project.
// Some modifications were applied to follow this project architecture specification.

#include "terminal.h"
#include "window.h"
#include "font.h"

#include "Sources/Utility/utility.h"
#include "SDL3/SDL_timer.h"

#include <algorithm>
#include <cstdint>
#include <fstream>

#define BAMBU_INTERNAL_PADDING 5
#define BAMBU_INTERNAL_TABULATION 4

#define BAMBU_MAX_CHARS(A, B) ((A - (BAMBU_INTERNAL_PADDING * 2)) / B)
#define BAMBU_MAX_LINES BAMBU_MAX_CHARS(BAMBU_SCREEN_HEIGHT, BAMBU_FONT_HEIGHT)
#define BAMBU_MAX_COLUMNS BAMBU_MAX_CHARS(BAMBU_SCREEN_WIDTH, BAMBU_FONT_WIDTH)

#define BAMBU_CALCULATE_INDEX(A, B) (A * BAMBU_MAX_COLUMNS + B)
#define BAMBU_CALCULATE_POSITION(A, B) (A * (B - 1) + BAMBU_INTERNAL_PADDING)

namespace Bambu
{
    struct ConsoleStyle {
        uint8_t fcolor;
        uint8_t bcolor;
        uint8_t flags;
    };

    struct ConsoleCursor : ConsoleStyle {
        bool enabled;
        uint32_t line;
        uint32_t column;
    };

    struct ConsoleGlyph {
        uint32_t line;
        uint32_t column;
        uint32_t pixels[BAMBU_FONT_SIZE];
    };

    struct ConsoleGlyphs {
        FontGlyph* buffer;
        uint32_t indexes[UINT16_MAX];
    };

    struct Terminal {
        WindowRef window;
        ConsoleCursor cursor;
        ConsoleCursor backup;
        ConsoleGlyphs glyphs;
        uint64_t cursor_time;
        bool cursor_visible;
    };

    static bool loadTerminalFont(TerminalRef terminal, const std::string& font_file)
    {
        auto font_size = GetFileSize(font_file);

        if (font_size == 0) {
            return false;
        }

        auto font_stream = std::ifstream(font_file, std::ios::binary);

        if (font_stream.fail()) {
            return false;
        }

        auto font_entries = font_size / sizeof(FontGlyph);
        auto font_buffer = new FontGlyph[font_entries];

        font_stream.read((char*)font_buffer, font_size);
        font_stream.close();

        for (int index = 0; index < font_entries; index++) {
            terminal->glyphs.indexes[font_buffer[index].codepoint] = index;
        }

        terminal->glyphs.buffer = font_buffer;

        return true;
    }

    TerminalRef TerminalCreate(WindowRef window_ptr, const std::string& font_file)
    {
        auto terminal_object = new Terminal();

        if (!loadTerminalFont(terminal_object, font_file)) {
            delete terminal_object;
            return nullptr;
        }

        terminal_object->window = window_ptr;

        terminal_object->cursor_time = 0;
        terminal_object->cursor_visible = true;

        terminal_object->cursor.enabled = true;
        terminal_object->cursor.line = BAMBU_INITIAL_POSITION;
        terminal_object->cursor.column = BAMBU_INITIAL_POSITION;
        terminal_object->cursor.fcolor = BAMBU_INITIAL_FOREGROUND;
        terminal_object->cursor.bcolor = BAMBU_INITIAL_BACKGROUND;

        TerminalResetCursor(terminal_object);

        return terminal_object;
    }

    WindowRef TerminalGetWindow(TerminalRef self)
    {
        return self->window;
    }

    void TerminalDestroy(TerminalRef self)
    {
        delete[] self->glyphs.buffer;
        delete self;
    }

    void TerminalSetForeground(TerminalRef self, uint8_t color_id)
    {
        self->cursor.fcolor = color_id;
    }

    void TerminalSetBackground(TerminalRef self, uint8_t color_id)
    {
        self->cursor.bcolor = color_id;
    }

    void TerminalInvertColors(TerminalRef self)
    {
        auto current_color = self->cursor.fcolor;

        self->cursor.fcolor = self->cursor.bcolor;
        self->cursor.bcolor = current_color;
    }

    void TerminalResetColors(TerminalRef self)
    {
        TerminalSetBackground(self, BAMBU_INITIAL_BACKGROUND);
        TerminalSetForeground(self, BAMBU_INITIAL_FOREGROUND);
    }

    void TerminalEnableCursor(TerminalRef self, bool value)
    {
        self->cursor_visible = value;
    }

    void TerminalMoveCursor(TerminalRef self, int line, int column)
    {
        self->cursor.line = std::min(std::max(line, BAMBU_INITIAL_POSITION), BAMBU_MAX_LINES);
        self->cursor.column = std::min(std::max(column, BAMBU_INITIAL_POSITION), BAMBU_MAX_COLUMNS);
    }

    void TerminalMoveCursorUp(TerminalRef self, int value)
    {
        TerminalMoveCursor(self, self->cursor.line - value, self->cursor.column);
    }

    void TerminalMoveCursorDown(TerminalRef self, int value)
    {
        TerminalMoveCursor(self, self->cursor.line + value, self->cursor.column);
    }

    void TerminalMoveCursorLeft(TerminalRef self, int value)
    {
        TerminalMoveCursor(self, self->cursor.line, self->cursor.column - value);
    }

    void TerminalMoveCursorRight(TerminalRef self, int value)
    {
        TerminalMoveCursor(self, self->cursor.line, self->cursor.column + value);
    }

    void TerminalStoreCursor(TerminalRef self)
    {
        self->backup = self->cursor;
    }

    void TerminalRestoreCursor(TerminalRef self)
    {
        self->cursor = self->backup;
    }

    void TerminalResetCursor(TerminalRef self)
    {
        TerminalMoveCursor(self, BAMBU_INITIAL_POSITION, BAMBU_INITIAL_POSITION);
        TerminalResetColors(self);
    }

    void TerminalNextLine(TerminalRef self)
    {
        if (self->cursor.line < BAMBU_MAX_LINES) {
            self->cursor.line++;
            return;
        }

        TerminalScrollScreen(self);
    }

    void TerminalNextspace(TerminalRef self)
    {
        if (self->cursor.column < BAMBU_MAX_COLUMNS) {
            self->cursor.column++;
            return;
        }

        TerminalNextLine(self);
        TerminalCarriageReturn(self);
    }

    void TerminalBackspace(TerminalRef self)
    {
        if (self->cursor.column == BAMBU_INITIAL_POSITION) {
            if (self->cursor.line == BAMBU_INITIAL_POSITION) {
                return;
            }

            self->cursor.column = BAMBU_MAX_COLUMNS;
            self->cursor.line--;

            return;
        }

        self->cursor.column--;
    }

    void TerminalTabulation(TerminalRef self)
    {
        self->cursor.column += BAMBU_INTERNAL_TABULATION - (self->cursor.column % BAMBU_INTERNAL_TABULATION);
    }

    void TerminalCarriageReturn(TerminalRef self)
    {
        self->cursor.column = BAMBU_INITIAL_POSITION;
    }

    void TerminalEmitBeep(TerminalRef self)
    {
        WindowAudioClear(self->window);
        WindowAudioEmitBeep(self->window, 100, 100);
        WindowAudioEmitBeep(self->window, 300, 100);
        WindowAudioFlush(self->window);
    }

    void TerminalScrollScreen(TerminalRef self)
    {
        auto target_y = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, 1);

        auto start_x = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, 1);
        auto start_y = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, 2);

        auto new_x = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, 1);
        auto new_y = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, BAMBU_MAX_LINES);

        auto end_x = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, BAMBU_MAX_COLUMNS);
        auto end_y = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, BAMBU_MAX_LINES + 1);

        auto target_index = WindowGraphicsCalculateIndex(self->window, start_x, target_y);
        auto start_index = WindowGraphicsCalculateIndex(self->window, start_x, start_y);
        auto end_index = WindowGraphicsCalculateIndex(self->window, end_x, end_y);

        auto frame_buffer = WindowGraphicsGetFrameBuffer(self->window);

        memcpy(frame_buffer + target_index, frame_buffer + start_index, (end_index - start_index) * sizeof(int));

        WindowGraphicsClear(self->window, new_x, new_y, self->cursor.bcolor);
    }

    void TerminalClearScreen(TerminalRef self)
    {
        WindowGraphicsClear(self->window, self->cursor.bcolor);
    }

    void TerminalEraseLine(TerminalRef self, bool erase_all)
    {
        auto current_position = self->cursor;
        auto initial_position = !erase_all ? current_position.column : 0;

        TerminalCarriageReturn(self);

        auto start_x = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, initial_position);
        auto start_y = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, self->cursor.line);

        auto end_x = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, BAMBU_MAX_COLUMNS + 1);
        auto end_y = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, current_position.line + 1);

        for (int y_pos = start_y; y_pos < end_y; y_pos++) {
            for (int x_pos = start_x; x_pos < end_x; x_pos++) {
                WindowGraphicsPlot(self->window, x_pos, y_pos, self->cursor.bcolor);
            }
        }

        self->cursor = current_position;
    }

    void TerminalEraseScreen(TerminalRef self, bool erase_all)
    {
        auto current_position = self->cursor;
        auto initial_position = !erase_all ? current_position.line : 0;

        for (int index = BAMBU_MAX_LINES; index > initial_position; index--) {
            TerminalMoveCursor(self, index, 0);
            TerminalEraseLine(self, true);
        }

        self->cursor = current_position;

        if (erase_all == false) {
            TerminalEraseLine(self, false);
        }
    }

    static void renderTerminalCursor(TerminalRef self)
    {
        if (self->cursor_visible) {
            auto y_pos = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, self->cursor.line);
            auto x_pos = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, self->cursor.column);

            WindowGraphicsCursor(self->window, x_pos, y_pos);
        }
    }

    void TerminalRenderCursor(TerminalRef self, bool force_render)
    {
        if (force_render || self->cursor.enabled) {
            auto current_tick = SDL_GetTicksNS();
            auto current_time = current_tick - self->cursor_time;

            if (current_time >= SDL_MS_TO_NS(400)) {
                self->cursor_visible = !self->cursor_visible;
                self->cursor_time = current_tick;
            }

            renderTerminalCursor(self);
        }
    }

    void TerminalUpdateScreen(TerminalRef self, bool force_render)
    {
        WindowGraphicsRender(self->window);
        TerminalRenderCursor(self, force_render);
        WindowGraphicsPresent(self->window);
    }

    void TerminalUpdateState(TerminalRef self, bool force_render)
    {
        WindowGraphicsRender(self->window);
        TerminalRenderCursor(self, force_render);
        WindowGraphicsPresent(self->window);
        WindowInputUpdate(self->window);
    }

    void TerminalEscape(TerminalRef self, ControlCode code_id, char arg_1, char arg_2)
    {
        // Some modifications were applied to replicate the same behavior that old terminal computer used to have.

        switch (code_id)
        {
            case ControlCode::RESET_COLORS:
            {
                TerminalResetColors(self);
                break;
            }

            case ControlCode::RESET_FOREGROUND:
            {
                TerminalSetForeground(self, BAMBU_INITIAL_FOREGROUND);
                break;
            }

            case ControlCode::RESET_BACKGROUND:
            {
                TerminalSetBackground(self, BAMBU_INITIAL_BACKGROUND);
                break;
            }

            case ControlCode::APPLY_FOREGROUND:
            {
                TerminalSetForeground(self, arg_1);
                break;
            }

            case ControlCode::APPLY_BACKGROUND:
            {
                TerminalSetBackground(self, arg_1);
                break;
            }

            case ControlCode::INVERT_COLORS:
            {
                TerminalInvertColors(self);
                break;
            }

            case ControlCode::SHOW_CURSOR:
            {
                TerminalEnableCursor(self, true);
                break;
            }

            case ControlCode::HIDE_CURSOR:
            {
                TerminalEnableCursor(self, false);
                break;
            }

            case ControlCode::MOVE_CURSOR:
            {
                TerminalMoveCursor(self, arg_1, arg_2);
                break;
            }

            case ControlCode::MOVE_CURSOR_UP:
            {
                TerminalMoveCursorUp(self, arg_1);
                break;
            }

            case ControlCode::MOVE_CURSOR_DOWN:
            {
                TerminalMoveCursorDown(self, arg_1);
                break;
            }

            case ControlCode::MOVE_CURSOR_LEFT:
            {
                TerminalMoveCursorLeft(self, arg_1);
                break;
            }

            case ControlCode::MOVE_CURSOR_RIGHT:
            {
                TerminalMoveCursorRight(self, arg_1);
                break;
            }

            case ControlCode::ERASE_LINE:
            {
                TerminalEraseLine(self, false);
                break;
            }

            case ControlCode::ERASE_SCREEN:
            {
                TerminalEraseScreen(self, false);
                break;
            }

            case ControlCode::CLEAR_LINE:
            {
                TerminalEraseLine(self, true);
                break;
            }

            case ControlCode::CLEAR_SCREEN:
            {
                TerminalEraseScreen(self, false);
                break;
            }

            case ControlCode::STORE_CURSOR:
            {
                TerminalStoreCursor(self);
                break;
            }

            case ControlCode::RESTORE_CURSOR:
            {
                TerminalRestoreCursor(self);
                break;
            }

            case ControlCode::RESET_CURSOR:
            {
                TerminalResetCursor(self);
                break;
            }

            default:
            {
                TerminalEmitBeep(self);
                break;
            }
        }
    }

    static void renderTerminalCharacter(TerminalRef self, short codepoint)
    {
        // Some modifications were applied to replicate the same behavior that old terminal computer used to have.

        auto cursor_line = BAMBU_CALCULATE_POSITION(BAMBU_FONT_HEIGHT, self->cursor.line);
        auto cursor_column = BAMBU_CALCULATE_POSITION(BAMBU_FONT_WIDTH, self->cursor.column);

        auto glyph_index = self->glyphs.indexes[codepoint];
        auto glyph_bitmap = self->glyphs.buffer[glyph_index];

        int bit_index = 0;

        for (int dest_height = 0; dest_height < BAMBU_FONT_HEIGHT; dest_height++) {
            for (int dest_width = 0; dest_width < BAMBU_FONT_WIDTH; dest_width++) {
                int target_x = cursor_column + dest_width;
                int target_y = cursor_line + dest_height;

                if (glyph_bitmap.bitmap[bit_index++]) {
                    WindowGraphicsPlot(self->window, target_x, target_y, self->cursor.fcolor);
                }
                else {
                    WindowGraphicsPlot(self->window, target_x, target_y, self->cursor.bcolor);
                }
            }
        }

        TerminalNextspace(self);
    }

    void TerminalType(TerminalRef self, short character)
    {
        // Some modifications were applied to replicate the same behavior that old terminal computer used to have.

        switch (character)
        {
            case '\a':
            {
                TerminalEmitBeep(self);
                break;
            }

            case '\t':
            {
                TerminalTabulation(self);
                break;
            }

            case '\b':
            {
                TerminalBackspace(self);
                break;
            }

            case '\n':
            {
                TerminalNextLine(self);
                break;
            }

            case '\r':
            {
                TerminalCarriageReturn(self);
                break;
            }

            case '\v':
            {
                TerminalNextLine(self);
                TerminalTabulation(self);
                break;
            }

            case '\f':
            {
                TerminalNextLine(self);
                TerminalNextLine(self);
                TerminalNextLine(self);
                TerminalCarriageReturn(self);
                break;
            }

            default:
            {
                renderTerminalCharacter(self, character);
                break;
            }
        }
    }

    static void parseTerminalCommand(TerminalRef self, ControlCode code, const std::string& string, int& string_index)
    {
        // Some modifications were applied to replicate the same behavior that old terminal computer used to have.

        auto first_str = std::string();
        auto second_str = std::string();

        while (string[string_index] != '\0') {
            char character = string[string_index++];

            if (character == '\1') {
                if (first_str.empty()) {
                    first_str = second_str;
                    second_str.clear();
                }

                break;
            }

            if (character == ',') {
                first_str = second_str;
                second_str.clear();
                continue;
            }

            second_str.push_back(character);
        }

        auto first_arg = strtol(first_str.c_str(), nullptr, 10);
        auto second_arg = strtol(first_str.c_str(), nullptr, 10);

        TerminalEscape(self, code, first_arg, second_arg);
    }

    static void parseTerminalEscape(TerminalRef self, const std::string& string, int& string_index)
    {
        // Some modifications were applied to replicate the same behavior that old terminal computer used to have.

        auto control_code = static_cast<ControlCode>(string[string_index++]);

        if (control_code == ControlCode::INVALID_COMMAND) {
            return;
        }

        if (string[string_index] == ',') {
            parseTerminalCommand(self, control_code, string, ++string_index);
            return;
        }

        TerminalEscape(self, control_code, 0, 0);
    }

    void TerminalPrint(TerminalRef self, const char* string, int length)
    {
        int index = 0;

        while (index < length) {
            short character = ParseStringCodepoint(string, index);

            if (character == '\e') {
                parseTerminalEscape(self, string, index);
                continue;
            }

            TerminalType(self, character);
        }
    }

    void TerminalPrint(TerminalRef self, const std::string& string)
    {
        TerminalPrint(self, string.c_str(), string.size());
    }

    void TerminalPrintLine(TerminalRef self, const std::string& string)
    {
        TerminalPrint(self, string);
        TerminalNextLine(self);
        TerminalCarriageReturn(self);
    }
}
