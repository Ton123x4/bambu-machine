#include "window.h"
#include "font.h"

#include "Sources/Colors/color.h"
#include "Sources/Utility/utility.h"

#include "SDL3/SDL_init.h"
#include "SDL3/SDL_blendmode.h"
#include "SDL3/SDL_keyboard.h"
#include "SDL3/SDL_messagebox.h"
#include "SDL3/SDL_pixels.h"
#include "SDL3/SDL_rect.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_scancode.h"
#include "SDL3/SDL_stdinc.h"
#include "SDL3/SDL_surface.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"

#include <cstdint>
#include <format>
#include <unordered_map>

#define BAMBU_FORMAT_STRING(X) #X
#define BAMBU_FORMAT_VERSION(X, Y, Z) BAMBU_FORMAT_STRING(X.Y.Z)

#define BAMBU_SCREEN_PITCH BAMBU_SCREEN_WIDTH * sizeof(int)
#define BAMBU_BUFFER_SIZE BAMBU_SCREEN_WIDTH * BAMBU_SCREEN_HEIGHT

#define BAMBU_TEXTURE_FORMAT 8
#define BAMBU_TEXTURE_SCALE 1

#define BAMBU_PIXEL_OPACITY 255
#define BAMBU_PIXEL_IGNORE 0

#define BAMBU_AUDIO_FREQ 16000
#define BAMBU_AUDIO_VOLUME 9000

namespace Bambu
{
    struct WindowGraphics {
        int32_t frame_buffer[BAMBU_BUFFER_SIZE];
        uint8_t enable_scanline;
        uint8_t enable_ignore;
        uint8_t ignore_color;
        uint8_t opacity_color;
        uint8_t texture_scale;
        uint8_t texture_width;
        uint8_t texture_height;
    };

    struct Window {
        std::string window_id;
        std::string window_name;
        SDL_Window* window;
        SDL_AudioStream* audio;
        SDL_Renderer* renderer;
        SDL_Texture* texture;
        SDL_Texture* scanlines;
        WindowGraphics graphics;
        InputCode input_code;
        short input_char;
        short audio_volume;
    };

    static const auto kApplicationVersion = BAMBU_FORMAT_VERSION(
        FORGE_VERSION_FIRST,
        FORGE_VERSION_SECOND,
        FORGE_VERSION_BUILD
    );

    static const auto kKeyboardInputCode = std::unordered_map<SDL_Scancode, InputCode>({
        { SDL_SCANCODE_F11, InputCode::INPUT_EXCLUSIVE },
        { SDL_SCANCODE_ESCAPE, InputCode::INPUT_ESCAPE },
        { SDL_SCANCODE_LCTRL, InputCode::INPUT_CONTROL },
        { SDL_SCANCODE_RCTRL, InputCode::INPUT_CONTROL },
        { SDL_SCANCODE_LSHIFT, InputCode::INPUT_SHIFT },
        { SDL_SCANCODE_RSHIFT, InputCode::INPUT_SHIFT },
        { SDL_SCANCODE_LALT, InputCode::INPUT_ALT },
        { SDL_SCANCODE_RALT, InputCode::INPUT_ALT },
        { SDL_SCANCODE_TAB, InputCode::INPUT_TAB },
        { SDL_SCANCODE_BACKSPACE, InputCode::INPUT_BACKSPACE },
        { SDL_SCANCODE_RETURN, InputCode::INPUT_RETURN },
        { SDL_SCANCODE_UP, InputCode::INPUT_UP },
        { SDL_SCANCODE_DOWN, InputCode::INPUT_DOWN },
        { SDL_SCANCODE_LEFT, InputCode::INPUT_LEFT },
        { SDL_SCANCODE_RIGHT, InputCode::INPUT_RIGHT },
    });

    WindowRef WindowCreate(const std::string& window_name, const std::string& window_id)
    {
        if (!SDL_Init(SDL_INIT_AUDIO | SDL_INIT_VIDEO)) {
            WindowMessage(window_name, std::format("Fatal error during the execution: {}", __FUNCTION__));
            return nullptr;
        }

        auto window_object = new Window(window_id, window_name);

        if (!WindowGraphicsInit(window_object) || !WindowAudioInit(window_object)) {
            WindowDestroy(window_object);
            return nullptr;
        }

        WindowInputClear(window_object);

        return window_object;
    }

    void WindowMessage(const std::string& window_name, const std::string& message)
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, window_name.c_str(), message.c_str(), nullptr);
    }

    void WindowDestroy(WindowRef self)
    {
        if (self->audio) {
            SDL_DestroyAudioStream(self->audio);
        }

        if (self->texture) {
            SDL_DestroyTexture(self->texture);
        }

        if (self->renderer) {
            SDL_DestroyRenderer(self->renderer);
        }

        if (self->window) {
            SDL_DestroyWindow(self->window);
        }

        SDL_Quit();

        delete self;
    }

    // Graphics API

    static void generateScanlines(WindowRef self)
    {
        SDL_SetRenderTarget(self->renderer, self->scanlines);
        SDL_SetRenderDrawColor(self->renderer, 0, 0, 0, 127);

        for (float y_pos = 0; y_pos < BAMBU_SCREEN_HEIGHT; y_pos+= 2) {
            SDL_RenderLine(self->renderer, 0, y_pos, BAMBU_SCREEN_WIDTH, y_pos);
        }

        SDL_SetRenderTarget(self->renderer, nullptr);
        SDL_SetRenderDrawColor(self->renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    }

    bool WindowGraphicsInit(WindowRef self)
    {
        SDL_SetAppMetadata(self->window_name.c_str(), kApplicationVersion, self->window_id.c_str());

        self->window = SDL_CreateWindow(self->window_name.c_str(), BAMBU_WINDOW_WIDTH, BAMBU_WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
        self->renderer = SDL_CreateRenderer(self->window, nullptr);
        self->texture = SDL_CreateTexture(self->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, BAMBU_SCREEN_WIDTH, BAMBU_SCREEN_HEIGHT);
        self->scanlines = SDL_CreateTexture(self->renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, BAMBU_SCREEN_WIDTH, BAMBU_SCREEN_HEIGHT);

        if (!self->window || !self->renderer || !self->texture) {
            WindowMessage(self->window_name, std::format("Fatal error during the execution: {}", __FUNCTION__));
            return false;
        }

        SDL_StartTextInput(self->window);
        SDL_SetWindowPosition(self->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        SDL_SetRenderLogicalPresentation(self->renderer, BAMBU_SCREEN_WIDTH, BAMBU_SCREEN_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

        SDL_SetTextureScaleMode(self->texture, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(self->scanlines, SDL_BLENDMODE_BLEND);

        // The screen must be black.

        WindowGraphicsSetScanline(self, true);
        WindowGraphicsSetDefault(self);
        WindowGraphicsClear(self, 0);

        generateScanlines(self);

        return true;
    }

    void WindowGraphicsSetTitle(WindowRef self, const char* name)
    {
        SDL_SetWindowTitle(self->window, name);
    }

    void WindowGraphicsSetFullScreen(WindowRef self, bool value)
    {
        SDL_SetWindowFullscreen(self->window, value);
    }

    void WindowGraphicsSetScanline(WindowRef self, bool value)
    {
        self->graphics.enable_scanline = value;
    }

    static auto convertBambuPixel(uint8_t color_id)
    {
        auto pixel_color = SDL_Color();
        auto pixel_tint = BAMBU_PIXEL_TINT(color_id);

        pixel_color.r = BAMBU_PIXEL_RED(pixel_tint, color_id);
        pixel_color.g = BAMBU_PIXEL_GREEN(pixel_tint, color_id);
        pixel_color.b = BAMBU_PIXEL_BLUE(pixel_tint, color_id);
        pixel_color.a = SDL_ALPHA_OPAQUE;

        return pixel_color;
    }

    static auto createNativePixel(uint8_t color_id)
    {
        auto new_color = convertBambuPixel(color_id);
        auto new_pixel = reinterpret_cast<int*>(&new_color);

        return *new_pixel;
    }

    static auto blendChannel(auto old_channel, auto new_channel, auto opacity)
    {
        // Source: https://stackoverflow.com/questions/1944095/how-to-mix-two-argb-pixels
        return (new_channel * opacity / 255) + (old_channel * 255 * (255 - opacity)) / (255 * 255);
    }

    static void blendPixels(int& old_pixel, int new_pixel, uint8_t opacity)
    {
        auto old_color = reinterpret_cast<SDL_Color*>(&old_pixel);
        auto new_color = reinterpret_cast<SDL_Color*>(&new_pixel);

        new_color->r = blendChannel(old_color->r, new_color->r, opacity);
        new_color->g = blendChannel(old_color->g, new_color->g, opacity);
        new_color->b = blendChannel(old_color->b, new_color->b, opacity);

        old_pixel = new_pixel;
    }

    int WindowGraphicsCalculateIndex(WindowRef self, int x, int y)
    {
        if (x < 0 || x >= BAMBU_SCREEN_WIDTH || y < 0 || y >= BAMBU_SCREEN_HEIGHT) {
            return BAMBU_SCREEN_INVALID_INDEX;
        }

        return y * BAMBU_SCREEN_WIDTH + x;
    }

    int* WindowGraphicsGetFrameBuffer(WindowRef self)
    {
        return self->graphics.frame_buffer;
    }

    void WindowGraphicsSetFormat(WindowRef self, int width, int height)
    {
        self->graphics.texture_width = width;
        self->graphics.texture_height = height;
    }

    void WindowGraphicsSetOpacity(WindowRef self, int value)
    {
        self->graphics.opacity_color = value;
    }

    void WindowGraphicsSetIgnore(WindowRef self, int color_id, bool activate)
    {
        self->graphics.enable_ignore = activate;
        self->graphics.ignore_color = color_id;
    }

    void WindowGraphicsSetScale(WindowRef self, int value)
    {
        self->graphics.texture_scale = value;
    }

    void WindowGraphicsSetDefault(WindowRef self)
    {
        WindowGraphicsSetFormat(self, BAMBU_TEXTURE_FORMAT, BAMBU_TEXTURE_FORMAT);
        WindowGraphicsSetScale(self, BAMBU_TEXTURE_SCALE);
        WindowGraphicsSetOpacity(self, BAMBU_PIXEL_OPACITY);
        WindowGraphicsSetIgnore(self, BAMBU_PIXEL_IGNORE, false);
    }

    int WindowGraphicsCalculateSize(WindowRef self)
    {
        return self->graphics.texture_width * self->graphics.texture_height;
    }

    void WindowGraphicsPlot(WindowRef self, int x, int y, int color_id)
    {
        auto pixel_color = createNativePixel(color_id);
        auto pixel_index = WindowGraphicsCalculateIndex(self, x, y);

        if (pixel_index == BAMBU_SCREEN_INVALID_INDEX) {
            return;
        }

        if (self->graphics.enable_ignore && color_id == self->graphics.ignore_color) {
            return;
        }

        blendPixels(self->graphics.frame_buffer[pixel_index], pixel_color, self->graphics.opacity_color);
    }

    void WindowGraphicsDraw(WindowRef self, int x, int y, uint8_t* buffer)
    {
        int texture_height = self->graphics.texture_height * self->graphics.texture_scale;
        int texture_width = self->graphics.texture_width * self->graphics.texture_scale;

        for (int height = 0, hindex = 0; height < texture_height; height++) {
            if (height > 0 && height % self->graphics.texture_scale == 0) {
                hindex++;
            }

            for (int width = 0, windex = 0; width < texture_width; width++) {
                if (width > 0 && width % self->graphics.texture_scale == 0) {
                    windex++;
                }

                WindowGraphicsPlot(self, x + width, y + height, buffer[hindex * self->graphics.texture_width + windex]);
            }
        }
    }

    void WindowGraphicsClear(WindowRef self, int x, int y, int color_id)
    {
        auto pixel_color = createNativePixel(color_id);
        auto pixel_index = WindowGraphicsCalculateIndex(self, x, y);

        if (pixel_index == BAMBU_SCREEN_INVALID_INDEX) {
            return;
        }

        for (int index = pixel_index; index < BAMBU_BUFFER_SIZE; index++) {
            blendPixels(self->graphics.frame_buffer[index], pixel_color, self->graphics.opacity_color);
        }
    }

    void WindowGraphicsClear(WindowRef self, int color_id)
    {
        auto pixel_color = createNativePixel(color_id);

        for (int index = 0; index < BAMBU_BUFFER_SIZE; index++) {
            blendPixels(self->graphics.frame_buffer[index], pixel_color, self->graphics.opacity_color);
        }
    }

    void WindowGraphicsRender(WindowRef self)
    {
        SDL_UpdateTexture(self->texture, nullptr, self->graphics.frame_buffer, BAMBU_SCREEN_PITCH);
        SDL_RenderTexture(self->renderer, self->texture, nullptr, nullptr);
    }

    void WindowGraphicsCursor(WindowRef self, int x, int y)
    {
        auto cursor_rect = SDL_FRect();

        cursor_rect.w = BAMBU_FONT_WIDTH;
        cursor_rect.h = BAMBU_FONT_HEIGHT;

        cursor_rect.x = x;
        cursor_rect.y = y;

        SDL_SetRenderDrawColor(self->renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(self->renderer, &cursor_rect);
    }

    void WindowGraphicsPresent(WindowRef self)
    {
        if (self->graphics.enable_scanline) {
            SDL_RenderTexture(self->renderer, self->scanlines, nullptr, nullptr);
        }

        SDL_RenderPresent(self->renderer);
        SDL_Delay(1000 / 60);
    }

    // Audio API

    bool WindowAudioInit(WindowRef self)
    {
        auto audio_spec = SDL_AudioSpec();

        audio_spec.channels = 1;
        audio_spec.format = SDL_AUDIO_S16;
        audio_spec.freq = BAMBU_AUDIO_FREQ;

        auto audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &audio_spec, NULL, NULL);

        if (audio_stream == nullptr) {
            WindowMessage(self->window_name, std::format("Fatal error during the execution: {}", __FUNCTION__));
            return false;
        }

        self->audio = audio_stream;

        WindowAudioVolume(self, BAMBU_AUDIO_VOLUME);
        WindowAudioResume(self);

        return true;
    }

    void WindowAudioPause(WindowRef self)
    {
        SDL_PauseAudioStreamDevice(self->audio);
    }

    void WindowAudioResume(WindowRef self)
    {
        SDL_ResumeAudioStreamDevice(self->audio);
    }

    void WindowAudioFlush(WindowRef self)
    {
        SDL_FlushAudioStream(self->audio);
    }

    void WindowAudioClear(WindowRef self)
    {
        SDL_ClearAudioStream(self->audio);
    }

    void WindowAudioVolume(WindowRef self, short volume)
    {
        self->audio_volume = volume;
    }

    void WindowAudioStream(WindowRef self, const int16_t* buffer, int size)
    {
        if (SDL_GetAudioStreamQueued(self->audio) < size) {
            SDL_PutAudioStreamData(self->audio, buffer, size);
        }
    }

    void WindowAudioEmitBeep(WindowRef self, int16_t frequency, int duration_ms)
    {
        // Source: https://github.com/EliteIntegrity/Roguelike-tutorial-series/blob/150ce06df6ce248bbe01e2fca4bbbbc6416d95f7/part%2016/Sound.cpp#L31
        // Source: https://github.com/ecmaos/ecmaos/blob/5c822a9ff87536fbf32ec69cc2f8faf39be91da6/core/utils/wasm/sdlsnake/sdlsnake.c#L28

        const auto audio_samples = duration_ms * BAMBU_AUDIO_FREQ / 1000;
        const auto audio_fade = audio_samples / 100;
        const auto audio_pi = SDL_PI_F * 2;

        auto audio_buffer = std::vector<Sint16>(audio_samples);

        for (int index = 0; index < audio_samples; index++) {
            float level = 1.0;

            if (index < audio_fade) {
                level = static_cast<float>(index) / audio_fade;
            }
            else if (index > audio_samples - audio_fade) {
                level = static_cast<float>(audio_samples - index) / audio_fade;
            }

            float time = index / static_cast<float>(BAMBU_AUDIO_FREQ);
            float sine = SDL_sinf(audio_pi * frequency * time);

            audio_buffer[index] = sine * level * self->audio_volume;
        }

        SDL_PutAudioStreamData(self->audio, audio_buffer.data(), audio_samples * sizeof(short));
    }

    void WindowAudioEmitBeeps(WindowRef self, const int16_t* samples, int size, int duration_ms)
    {
        for (int index = 0; index < size; index++) {
            WindowAudioEmitBeep(self, samples[index], duration_ms);
        }
    }

    void WindowAudioEmitMelody(WindowRef self, const int16_t* samples, const uint16_t* tempo, int size)
    {
        for (int index = 0; index < size; index++) {
            WindowAudioEmitBeep(self, samples[index], tempo[index]);
        }
    }

    // Input API

    auto handleInputEvent(WindowRef self, SDL_Event& event)
    {
        if (kKeyboardInputCode.contains(event.key.scancode)) {
            return kKeyboardInputCode.at(event.key.scancode);
        }

        if (WindowCheckInput(self, InputCode::INPUT_CHARACTER)) {
            return WindowGetInput(self);
        }

        return InputCode::INPUT_UNKNOWN;
    }

    void WindowInputUpdate(WindowRef self)
    {
        SDL_Event window_event = {};

        WindowInputClear(self);

        while (SDL_PollEvent(&window_event)) {
            switch (window_event.type) {
                case SDL_EVENT_QUIT:
                {
                    self->input_code = InputCode::INPUT_SHUTDOWN;
                    break;
                }

                case SDL_EVENT_TEXT_INPUT:
                {
                    self->input_code = InputCode::INPUT_CHARACTER;
                    self->input_char = GetStringCodepoint(window_event.text.text, 0);
                    break;
                }

                case SDL_EVENT_KEY_DOWN:
                {
                    self->input_code = handleInputEvent(self, window_event);
                    break;
                }

                default:
                {
                    break;
                }
            }
        }
    }

    void WindowInputClear(WindowRef self)
    {
        self->input_code = InputCode::INPUT_NONE;
        self->input_char = '\0';
    }

    InputCode WindowGetInput(WindowRef self)
    {
        return self->input_code;
    }

    short WindowGetChar(WindowRef self)
    {
        return self->input_char;
    }

    bool WindowCheckInput(WindowRef self, InputCode input_code)
    {
        return self->input_code == input_code;
    }

    bool WindowCheckChar(WindowRef self, short character)
    {
        return self->input_char == character;
    }
}
