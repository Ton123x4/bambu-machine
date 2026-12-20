#include "processor.h"
#include "opcodes.h"

#include <cstdint>

namespace Bambu
{
    struct Processor {
        ProcessorStatus status;
        HandlerRef interrupt;
        uint8_t* memory_start;
        uint8_t* memory_end;
        uint32_t registers[8];
        uint32_t stack_memory[255];
        uint8_t stack_ptr;
        uint32_t cycles;
    };

    ProcessorRef ProcessorCreate(HandlerRef handler)
    {
        auto machine_object = new Processor();

        machine_object->status = ProcessorStatus::OK;
        machine_object->interrupt = handler;
        machine_object->stack_ptr = 0;

        machine_object->memory_start = nullptr;
        machine_object->memory_end = 0;

        machine_object->cycles = 0;

        return machine_object;
    }

    void ProcessorDestroy(ProcessorRef self)
    {
        delete(self);
    }

    ProcessorStatus ProcessorGetStatus(ProcessorRef self)
    {
        return self->status;
    }

    void ProcessorSetStatus(ProcessorRef self, ProcessorStatus code)
    {
        self->status = code;
    }

    bool ProcessorCheckStatus(ProcessorRef self, ProcessorStatus code)
    {
        return self->status == code;
    }

    void ProcessorMemorySet(ProcessorRef self, uint8_t* memory, int length)
    {
        self->memory_start = memory;
        self->memory_end = memory + length;
    }

    void* ProcessorMemoryGet(ProcessorRef self, int offset)
    {
        auto address = self->memory_start + offset;

        if (ProcessorMemoryCheck(self, address)) [[likely]] {
            return address;
        }

        return nullptr;
    }

    bool ProcessorMemoryCheck(ProcessorRef self, const void* ptr)
    {
        return ptr >= self->memory_start && ptr <= self->memory_end;
    }

    bool ProcessorMemoryCheck(ProcessorRef self, const void* ptr, int length)
    {
        if (!ProcessorMemoryCheck(self, ptr)) {
            return false;
        }

        return ProcessorMemoryCheck(self, (char*)ptr + length);
    }

    int ProcessorMemoryCheckNull(ProcessorRef self, const void* ptr)
    {
        auto memory_end = reinterpret_cast<const char*>(self->memory_end);
        auto string_start = reinterpret_cast<const char*>(ptr);
        auto string_ptr = reinterpret_cast<const char*>(ptr);

        while (*string_ptr++ != 0) {
            if (string_ptr > memory_end) {
                return BAMBU_PROCESSOR_INVALID;
            }
        }

        return string_ptr - string_start - 1;
    }

    uint16_t ProcessorRegisterGet(ProcessorRef self, int index)
    {
        return self->registers[index];
    }

    void ProcessorRegisterSet(ProcessorRef self, int index, uint16_t value)
    {
        self->registers[index] = value;
    }

    bool ProcessorStackIsEmpty(ProcessorRef self)
    {
        return self->stack_ptr == 0;
    }

    bool ProcessorStackIsFull(ProcessorRef self)
    {
        return self->stack_ptr == 255;
    }

    void ProcessorStackPush(ProcessorRef self, int value)
    {
        if (ProcessorStackIsFull(self)) [[unlikely]] {
            ProcessorSetStatus(self, ProcessorStatus::STACK_OVERFLOW);
            return;
        }

        self->stack_memory[self->stack_ptr++] = value;
    }

    int ProcessorStackPop(ProcessorRef self)
    {
        if (ProcessorStackIsEmpty(self)) [[unlikely]] {
            ProcessorSetStatus(self, ProcessorStatus::STACK_UNDERFLOW);
            return 0;
        }

        return self->stack_memory[--self->stack_ptr];
    }

    int ProcessorStackPeak(ProcessorRef self, uint8_t index)
    {
        if (index > 0 && self->stack_ptr == 0) [[unlikely]] {
            ProcessorSetStatus(self, ProcessorStatus::STACK_REFERROR);
            return 0;
        }

        if (index > self->stack_ptr) [[unlikely]] {
            ProcessorSetStatus(self, ProcessorStatus::STACK_REFERROR);
            return 0;
        }

        return self->stack_memory[self->stack_ptr - index];
    }

    int ProcessorGetCycles(ProcessorRef self)
    {
        return self->cycles;
    }

    static inline bool isMachineRunning(ProcessorRef self, void* ptr)
    {
        if (!ProcessorMemoryCheck(self, ptr)) [[unlikely]] {
            ProcessorSetStatus(self, ProcessorStatus::ILLEGAL_ACCESS);
            return false;
        }

        return ProcessorCheckStatus(self, ProcessorStatus::OK);
    }

    static inline auto getInstructionValue(ProcessorRef self, Instruction* instruction, bool source_mode)
    {
        if (instruction->opmode == OpMode::REGISTER) {
            return self->registers[source_mode ? instruction->right : instruction->left];
        }

        return instruction->value;
    }

    template<typename T = Instruction>
    static inline auto getProgramAddress(ProcessorRef self, int offset)
    {
        return reinterpret_cast<T*>(self->memory_start + offset);
    }

    template<typename T = Instruction>
    static inline auto getProgramAddress(ProcessorRef self, Instruction* instruction, bool source_mode)
    {
        return getProgramAddress<T>(self, getInstructionValue(self, instruction, source_mode));
    }

    static inline auto getCurrentPosition(ProcessorRef self, Instruction* program_counter)
    {
        return reinterpret_cast<uint8_t*>(program_counter) - self->memory_start;
    }

    void ProcessorExecute(ProcessorRef self, void* ptr)
    {
        // Source: https://blog.tigris.fr/2021/07/28/writing-an-emulator-timing-is-key/

        auto program_counter = static_cast<Instruction*>(ptr);

        while (isMachineRunning(self, program_counter)) {
            if (self->cycles++ % 4 != 0) {
                continue;
            }

            auto instruction = program_counter++;

            switch (instruction->opcode) {
                case OP_MOV:
                {
                    self->registers[instruction->left] = getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_LDB:
                {
                    auto program_data = getProgramAddress<char>(self, instruction, true);

                    if (ProcessorMemoryCheck(self, program_data)) [[likely]] {
                        self->registers[instruction->left] = *program_data;
                        break;
                    }

                    ProcessorSetStatus(self, ProcessorStatus::ILLEGAL_ACCESS);
                    return;
                }

                case OP_LDR:
                {
                    auto program_data = getProgramAddress<short>(self, instruction, true);

                    if (ProcessorMemoryCheck(self, program_data)) [[likely]] {
                        self->registers[instruction->left] = *program_data;
                        break;
                    }

                    ProcessorSetStatus(self, ProcessorStatus::ILLEGAL_ACCESS);
                    return;
                }


                case OP_STB:
                {
                    auto program_data = getProgramAddress<char>(self, instruction, true);

                    if (ProcessorMemoryCheck(self, program_data)) [[likely]] {
                        *program_data = static_cast<char>(self->registers[instruction->left]);
                        break;
                    }

                    ProcessorSetStatus(self, ProcessorStatus::ILLEGAL_ACCESS);
                    return;
                }

                case OP_STR:
                {
                    auto program_data = getProgramAddress<short>(self, instruction, true);

                    if (ProcessorMemoryCheck(self, program_data)) [[likely]] {
                        *program_data = static_cast<short>(self->registers[instruction->left]);
                        break;
                    }

                    ProcessorSetStatus(self, ProcessorStatus::ILLEGAL_ACCESS);
                    return;
                }

                case OP_PUSH:
                {
                    ProcessorStackPush(self, getInstructionValue(self, instruction, false));
                    break;
                }

                case OP_POP:
                {
                    self->registers[instruction->left] = ProcessorStackPop(self);
                    break;
                }

                case OP_GET:
                {
                    self->registers[instruction->left] = ProcessorStackPeak(self, instruction->value);
                    break;
                }

                case OP_ADD:
                {
                    self->registers[instruction->left] += getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_SUB:
                {
                    self->registers[instruction->left] -= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_MUL:
                {
                    self->registers[instruction->left] *= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_DIV:
                {
                    self->registers[instruction->left] /= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_NEG:
                {
                    self->registers[instruction->left] = ~self->registers[instruction->left];
                    break;
                }

                case OP_AND:
                {
                    self->registers[instruction->left] &= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_OR:
                {
                    self->registers[instruction->left] |= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_XOR:
                {
                    self->registers[instruction->left] ^= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_SHL:
                {
                    self->registers[instruction->left] <<= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_SHR:
                {
                    self->registers[instruction->left] >>= getInstructionValue(self, instruction, true);
                    break;
                }

                case OP_JZE:
                {
                    if (self->registers[instruction->left] == 0) {
                        program_counter += getInstructionValue(self, instruction, true);
                    }

                    break;
                }

                case OP_JNZ:
                {
                    if (self->registers[instruction->left] != 0) {
                        program_counter += getInstructionValue(self, instruction, true);
                    }

                    break;
                }

                case OP_JLT:
                {
                    auto reg_value = static_cast<short>(self->registers[instruction->left]);

                    if (reg_value < 0) {
                        program_counter += getInstructionValue(self, instruction, true);
                    }

                    break;
                }

                case OP_JLE:
                {
                    auto reg_value = static_cast<short>(self->registers[instruction->left]);

                    if (reg_value <= 0) {
                        program_counter += getInstructionValue(self, instruction, true);
                    }

                    break;
                }

                case OP_JGT:
                {
                    auto reg_value = static_cast<short>(self->registers[instruction->left]);

                    if (reg_value > 0) {
                        program_counter += getInstructionValue(self, instruction, true);
                    }

                    break;
                }

                case OP_JGE:
                {
                    auto reg_value = static_cast<short>(self->registers[instruction->left]);

                    if (reg_value >= 0) {
                        program_counter += getInstructionValue(self, instruction, true);
                    }

                    break;
                }

                case OP_JMP:
                {
                    program_counter = getProgramAddress(self, instruction, false);
                    break;
                }

                case OP_CALL:
                {
                    ProcessorStackPush(self, getCurrentPosition(self, program_counter));
                    program_counter = getProgramAddress(self, instruction, false);
                    break;
                }

                case OP_INT:
                {
                    self->interrupt(getInstructionValue(self, instruction, false));
                    break;
                }

                case OP_RET:
                {
                    program_counter = getProgramAddress<Instruction>(self, ProcessorStackPop(self));
                    break;
                }

                case OP_HLT:
                {
                    ProcessorSetStatus(self, ProcessorStatus::HALTED);
                    return;
                }

                default:
                {
                    ProcessorSetStatus(self, ProcessorStatus::ILLEGAL_OPCODE);
                    return;
                }
            }
        }
    }
}
