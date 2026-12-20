#pragma once

#include <cstdint>

#define BAMBU_PROCESSOR_INVALID -1

namespace Bambu
{
    typedef struct Processor *ProcessorRef;

    typedef void (*HandlerRef)(int);

    enum struct ProcessorStatus {
        OK,
        RESET,
        HALTED,
        ABORTED,
        STACK_UNDERFLOW,
        STACK_OVERFLOW,
        STACK_REFERROR,
        ILLEGAL_ACCESS,
        ILLEGAL_OPCODE,
        INVALID_ARGUMENT,
        INVALID_INTERRUPT
    };

    ProcessorRef ProcessorCreate(HandlerRef handler);

    void ProcessorDestroy(ProcessorRef self);

    ProcessorStatus ProcessorGetStatus(ProcessorRef self);

    void ProcessorSetStatus(ProcessorRef self, ProcessorStatus code);

    bool ProcessorCheckStatus(ProcessorRef self, ProcessorStatus code);

    void ProcessorMemorySet(ProcessorRef self, uint8_t* memory, int length);

    void* ProcessorMemoryGet(ProcessorRef self, int offset);

    bool ProcessorMemoryCheck(ProcessorRef self, const void* ptr);

    bool ProcessorMemoryCheck(ProcessorRef self, const void* ptr, int length);

    int ProcessorMemoryCheckNull(ProcessorRef self, const void* ptr);

    uint16_t ProcessorRegisterGet(ProcessorRef self, int index);

    void ProcessorRegisterSet(ProcessorRef self, int index, uint16_t value);

    bool ProcessorStackIsEmpty(ProcessorRef self);

    bool ProcessorStackIsFull(ProcessorRef self);

    void ProcessorStackPush(ProcessorRef self, int value);

    int ProcessorStackPush(ProcessorRef self);

    int ProcessorStackPeak(ProcessorRef self, uint8_t index);

    int ProcessorGetCycles(ProcessorRef self);

    void ProcessorExecute(ProcessorRef self, void* ptr);
}
