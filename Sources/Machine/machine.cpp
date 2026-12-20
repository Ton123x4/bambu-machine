#include "machine.h"
#include "interrupts.h"
#include "processor.h"
#include "registers.h"
#include "registry.h"
#include "terminal.h"
#include "window.h"

#include "Sources/Utility/filesystem.h"
#include "Sources/Utility/utility.h"
#include "SDL3/SDL_filesystem.h"

#include <cstdint>

namespace Bambu
{
    WindowRef window_ptr = nullptr;
    TerminalRef terminal_ptr = nullptr;
    RegistryRef registry_ptr = nullptr;
    ProcessorRef processor_ptr = nullptr;

    bool MachineStartup(const std::string& terminal_id)
    {
        auto base_path = SDL_GetBasePath();
        auto preferred_path = SDL_GetPrefPath(BAMBU_MACHINE_NAME, BAMBU_MACHINE_DATA);

        auto firmware_font = CreateFilePath(base_path, std::format("{}.{}", terminal_id, BAMBU_MACHINE_FNT));
        auto registry_path = CreateFilePath(preferred_path, std::format("{}.{}", terminal_id, BAMBU_MACHINE_DB));

        if (window_ptr = WindowCreate(BAMBU_MACHINE_NAME, BAMBU_MACHINE_CODE); window_ptr == nullptr) {
            return false;
        }

        if (terminal_ptr = TerminalCreate(window_ptr, firmware_font.string()); terminal_ptr == nullptr) {
            return false;
        }

        if (registry_ptr = RegistryInit(registry_path.string()); registry_ptr == nullptr) {
            WindowMessage(BAMBU_MACHINE_NAME, std::format("Failed to load Bambu Machine Registry: {}", registry_path.string()));
            return false;
        }

        if (processor_ptr = ProcessorCreate(MachineInterrupt); processor_ptr == nullptr) {
            return false;
        }

        return true;
    }

    void MachineShutdown()
    {
        if (processor_ptr) {
            ProcessorDestroy(processor_ptr);
        }

        if (registry_ptr) {
            RegistryRelease(registry_ptr);
        }

        if (terminal_ptr) {
            TerminalDestroy(terminal_ptr);
        }

        if (window_ptr) {
            WindowDestroy(window_ptr);
        }
    }

    static void renderTerminalException(const std::string& error_message)
    {
        TerminalClearScreen(terminal_ptr);
        TerminalResetCursor(terminal_ptr);

        TerminalInvertColors(terminal_ptr);
        TerminalPrintLine(terminal_ptr, "MD-DOS Exception\n\r");

        TerminalInvertColors(terminal_ptr);
        TerminalPrintLine(terminal_ptr, error_message.c_str());

        TerminalPrint(terminal_ptr, "\n\rPress Escape to shutdown...\a");

        while (!WindowCheckInput(window_ptr, InputCode::INPUT_SHUTDOWN)) {
            if (WindowCheckInput(window_ptr, InputCode::INPUT_ESCAPE)) {
                break;
            }

            TerminalUpdateScreen(terminal_ptr);
            WindowInputUpdate(window_ptr);
        }
    }

    bool MachineExecute(const std::string& filename)
    {
        auto firmware_bytes = LoadBinaryFile(filename);

        if (!firmware_bytes.has_value()) {
            renderTerminalException(std::format("Failed to load firmware binary file '{}'", filename));
            return false;
        }

        ProcessorMemorySet(processor_ptr, firmware_bytes->data(), firmware_bytes->size());
        ProcessorExecute(processor_ptr, firmware_bytes->data());

        auto processor_status = ProcessorGetStatus(processor_ptr);

        if (processor_status > ProcessorStatus::HALTED) {
            renderTerminalException(std::format("Unrecoverable processor exception: {}", static_cast<int>(processor_status)));
        }

        return processor_status == ProcessorStatus::RESET;
    }

    void MachineInterrupt(int code)
    {
        auto int_code = static_cast<InterruptCode>(code);

        auto reg_x = ProcessorRegisterGet(processor_ptr, BAMBU_REGISTER_X);
        auto reg_y = ProcessorRegisterGet(processor_ptr, BAMBU_REGISTER_Y);
        auto reg_z = ProcessorRegisterGet(processor_ptr, BAMBU_REGISTER_Z);

        switch (int_code)
        {
            case InterruptCode::TERMINAL_TYPE:
            {
                TerminalType(terminal_ptr, reg_x);
                break;
            }

            case InterruptCode::TERMINAL_PRINT:
            {
                auto string_ptr = ProcessorMemoryGet(processor_ptr, reg_x);
                auto string_length = ProcessorMemoryCheckNull(processor_ptr, string_ptr);

                if (string_length == BAMBU_PROCESSOR_INVALID) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                TerminalPrint(terminal_ptr, (char*)string_ptr, string_length);
                break;
            }

            case InterruptCode::TERMINAL_PRINTN:
            {
                auto string_ptr = ProcessorMemoryGet(processor_ptr, reg_x);

                if (!ProcessorMemoryCheck(processor_ptr, string_ptr, reg_y)) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                TerminalPrint(terminal_ptr, reinterpret_cast<char*>(string_ptr), reg_y);
                break;
            }

            case InterruptCode::TERMINAL_CURSOR:
            {
                TerminalEnableCursor(terminal_ptr, reg_x);
                break;
            }

            case InterruptCode::TERMINAL_SCROLL:
            {
                TerminalScrollScreen(terminal_ptr);
                break;
            }

            case InterruptCode::TERMINAL_CONTROL:
            {
                TerminalEscape(terminal_ptr, static_cast<ControlCode>(reg_x), reg_y, reg_z);
                break;
            }

            case InterruptCode::TERMINAL_UPDATE:
            {
                TerminalUpdateState(terminal_ptr);
                break;
            }

            case InterruptCode::TERMINAL_TITLE:
            {
                auto string_ptr = ProcessorMemoryGet(processor_ptr, reg_x);
                auto string_length = ProcessorMemoryCheckNull(processor_ptr, string_ptr);

                if (string_length == BAMBU_PROCESSOR_INVALID) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                WindowGraphicsSetTitle(window_ptr, (char*)string_ptr);
                break;
            }

            case InterruptCode::TERMINAL_CYCLES:
            {
                ProcessorStackPush(processor_ptr, ProcessorGetCycles(processor_ptr));
                break;
            }

            case InterruptCode::TERMINAL_SHUTDOWN:
            {
                ProcessorSetStatus(processor_ptr, ProcessorStatus::HALTED);
                break;
            }

            case InterruptCode::SCREEN_SET_FORMAT:
            {
                WindowGraphicsSetFormat(window_ptr, reg_x, reg_y);
                break;
            }

            case InterruptCode::SCREEN_SET_OPACITY:
            {
                WindowGraphicsSetOpacity(window_ptr, reg_x);
                break;
            }

            case InterruptCode::SCREEN_SET_IGNORE:
            {
                WindowGraphicsSetIgnore(window_ptr, reg_x, reg_y);
                break;
            }

            case InterruptCode::SCREEN_SET_SCALE:
            {
                WindowGraphicsSetScale(window_ptr, reg_x);
                break;
            }

            case InterruptCode::SCREEN_SET_DEFAULT:
            {
                WindowGraphicsSetDefault(window_ptr);
                break;
            }

            case InterruptCode::SCREEN_PLOT_PIXEL:
            {
                WindowGraphicsPlot(window_ptr, reg_x, reg_y, reg_z);
                break;
            }

            case InterruptCode::SCREEN_DRAW_TEXTURE:
            {
                auto texture_ptr = (uint8_t*)ProcessorMemoryGet(processor_ptr, reg_z);
                auto texture_size = WindowGraphicsCalculateSize(window_ptr);

                if (!ProcessorMemoryCheck(processor_ptr, texture_ptr, texture_size)) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                WindowGraphicsDraw(window_ptr, reg_x, reg_y, texture_ptr);
                break;
            }

            case InterruptCode::SCREEN_CLEAR:
            {
                WindowGraphicsClear(window_ptr, reg_x);
                break;
            }

            case InterruptCode::SCREEN_SCANLINE:
            {
                WindowGraphicsSetScanline(window_ptr, reg_x);
                break;
            }

            case InterruptCode::SCREEN_RENDER:
            {
                WindowGraphicsRender(window_ptr);
                break;
            }

            case InterruptCode::SCREEN_PRESENT:
            {
                WindowGraphicsPresent(window_ptr);
                break;
            }

            case InterruptCode::AUDIO_PAUSE:
            {
                WindowAudioPause(window_ptr);
                break;
            }

            case InterruptCode::AUDIO_RESUME:
            {
                WindowAudioResume(window_ptr);
                break;
            }

            case InterruptCode::AUDIO_VOLUME:
            {
                WindowAudioVolume(window_ptr, reg_x);
                break;
            }

            case InterruptCode::AUDIO_FLUSH:
            {
                WindowAudioFlush(window_ptr);
                break;
            }

            case InterruptCode::AUDIO_CLEAR:
            {
                WindowAudioClear(window_ptr);
                break;
            }

            case InterruptCode::AUDIO_BEEP:
            {
                WindowAudioEmitBeep(window_ptr, reg_x, reg_y);
                break;
            }

            case InterruptCode::AUDIO_MELODY:
            {
                auto melody_ptr = (int16_t*)ProcessorMemoryGet(processor_ptr, reg_x);
                auto tempo_ptr = (uint16_t*)ProcessorMemoryGet(processor_ptr, reg_y);

                if (!ProcessorMemoryCheck(processor_ptr, melody_ptr, reg_z * sizeof(int16_t))) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                if (!ProcessorMemoryCheck(processor_ptr, tempo_ptr, reg_z * sizeof(int16_t))) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                WindowAudioEmitMelody(window_ptr, melody_ptr, tempo_ptr, reg_z);
                break;
            }

            case InterruptCode::AUDIO_STREAM:
            {
                auto audio_ptr = (int16_t*)ProcessorMemoryGet(processor_ptr, reg_x);

                if (!ProcessorMemoryCheck(processor_ptr, audio_ptr, reg_y * sizeof(int16_t))) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                WindowAudioStream(window_ptr, audio_ptr, reg_y);
                break;
            }

            case InterruptCode::INPUT_UPDATE:
            {
                WindowInputUpdate(window_ptr);
                break;
            }

            case InterruptCode::INPUT_GET_INPUT:
            {
                ProcessorStackPush(processor_ptr, static_cast<int>(WindowGetInput(window_ptr)));
                break;
            }

            case InterruptCode::INPUT_GET_CHAR:
            {
                ProcessorStackPush(processor_ptr, WindowGetChar(window_ptr));
                break;
            }

            case InterruptCode::INPUT_CHECK_INPUT:
            {
                ProcessorStackPush(processor_ptr, WindowCheckInput(window_ptr, static_cast<InputCode>(reg_x)));
                break;
            }

            case InterruptCode::INPUT_CHECK_CHAR:
            {
                ProcessorStackPush(processor_ptr, WindowCheckChar(window_ptr, reg_x));
                break;
            }

            case InterruptCode::REGISTRY_FETCH:
            {
                auto string_ptr = ProcessorMemoryGet(processor_ptr, reg_x);
                auto string_length = ProcessorMemoryCheckNull(processor_ptr, string_ptr);
                auto registry_operation = reg_y ? RegistryCreate : RegistryFetch;

                if (string_length == BAMBU_PROCESSOR_INVALID) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                ProcessorStackPush(processor_ptr, registry_operation(registry_ptr, static_cast<char*>(string_ptr)));
                break;
            }

            case InterruptCode::REGISTRY_READ:
            {
                auto buffer_ptr = ProcessorMemoryGet(processor_ptr, reg_y);

                if (!ProcessorMemoryCheck(processor_ptr, buffer_ptr, reg_z)) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                RegistryRead(registry_ptr, reg_x, buffer_ptr, reg_z);
                break;
            }

            case InterruptCode::REGISTRY_UPDATE:
            {
                auto buffer_ptr = ProcessorMemoryGet(processor_ptr, reg_y);

                if (!ProcessorMemoryCheck(processor_ptr, buffer_ptr, reg_z)) {
                    ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_ARGUMENT);
                    break;
                }

                RegistryUpdate(registry_ptr, reg_x, buffer_ptr, reg_z);
                break;
            }

            case InterruptCode::REGISTRY_DELETE:
            {
                RegistryDelete(registry_ptr, reg_x);
                break;
            }

            default:
            {
                ProcessorSetStatus(processor_ptr, ProcessorStatus::INVALID_INTERRUPT);
                break;
            }
        }
    }
}
