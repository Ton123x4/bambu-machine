#pragma once

#include "Sources/Machine/opcodes.h"
#include "token.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace Bambu
{
    using NodePtr = std::shared_ptr<struct Node>;

    enum struct NodeType {
        LABEL,
        EMBED,
        ARRAYZ,
        ARRAYB,
        ARRAYW,
        INSTRUCTION,
        RINSTRUCTION,
        LINSTRUCTION,
        IINSTRUCTION
    };

    struct Node {
        const NodeType type;

        Node(NodeType type)
            : type(type) {}
    };

    struct ByteArrayNode : public Node {
        std::vector<uint8_t> values;

        ByteArrayNode()
            : Node(NodeType::ARRAYB) {}
    };

    struct WordArrayNode : public Node {
        std::vector<uint16_t> values;

        WordArrayNode()
            : Node(NodeType::ARRAYW) {}
    };

    struct SimpleNode : public Node {
        const Token value;

        SimpleNode(NodeType type, const Token& value)
            : Node(type), value(value) {}
    };

    struct InstructionNode : public Node {
        const Opcode opcode;

        InstructionNode(Opcode opcode)
            : Node(NodeType::INSTRUCTION), opcode(opcode) {}

        InstructionNode(NodeType type, Opcode opcode)
            : Node(type), opcode(opcode) {}
    };

    struct RInstructionNode : public InstructionNode {
        const uint8_t left;
        const uint8_t right;

        RInstructionNode(Opcode opcode, uint8_t left, uint8_t right)
            : InstructionNode(NodeType::RINSTRUCTION, opcode), left(left), right(right) {}
    };

    struct LInstructionNode : public InstructionNode {
        const uint8_t left;
        const Token value;

        LInstructionNode(Opcode opcode, uint8_t left, const Token& value)
            : InstructionNode(NodeType::LINSTRUCTION, opcode), left(left), value(value) {}
    };

    struct IInstructionNode : public InstructionNode {
        const OpMode mode;
        const uint8_t left;
        const uint32_t value;

        IInstructionNode(Opcode opcode, OpMode mode, uint8_t left, uint32_t value)
            : InstructionNode(NodeType::IINSTRUCTION, opcode), mode(mode), left(left), value(value) {}
    };
}
