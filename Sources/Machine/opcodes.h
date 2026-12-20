#pragma once

#include <cstdint>

namespace Bambu
{
    enum struct OpMode : uint32_t {
        IMMEDIATE,
        REGISTER
    };

    struct Instruction {
        uint32_t opcode:5;  // 31 opcodes
        OpMode opmode:1;  // 0 = I, 1 = R
        uint32_t left:3;  // 7 registers
        uint32_t right:3;  // 7 registers
        uint32_t value:20;  // 1048575
    };

    #ifndef OPCODE
    #define OPCODE(O, T) OP_##O,
    #endif

    enum Opcode {
        #include "opcodes.def"
    };

    #undef OPCODE
}
