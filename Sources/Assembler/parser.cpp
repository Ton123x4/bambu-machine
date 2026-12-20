#include "parser.h"
#include "nodes.h"
#include "token.h"

#include "Sources/Machine/opcodes.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Bambu
{
    static constexpr auto MAX_REGISTERS = 7;
    static constexpr auto MAX_IMMEDIATE = 1048575;

    static const std::unordered_map<std::string, Opcode> kAssemblyInstructions = {
        #define OPCODE(O, T) { #O, OP_##O },
        #include "Sources/Machine/opcodes.def"
        #undef OPCODE
    };

    enum struct RegisterValue {
        LABEL,
        REGISTER,
        IMMEDIATE
    };

    bool ParserHasNext(ParserContext& context)
    {
        return context.index < context.tokens.size();
    }

    const Token& ParserCurrentToken(ParserContext& context)
    {
        return context.tokens.at(context.index - 1);
    }

    const Token& ParserPeekToken(ParserContext& context)
    {
        return context.tokens.at(context.index);
    }

    const Token& ParserNextToken(ParserContext& context)
    {
        return context.tokens.at(context.index++);
    }

    bool ParserMatchToken(ParserContext& context, TokenKind kind)
    {
        if (ParserHasNext(context)) {
            auto token = ParserPeekToken(context);

            if (token.kind == kind) {
                return true;
            }
        }

        return false;
    }

    bool ParserConsumeToken(ParserContext& context, TokenKind kind)
    {
        if (ParserMatchToken(context, kind)) {
            ParserNextToken(context);
            return true;
        }

        return false;
    }

    static auto& consumeStringToken(ParserContext& context)
    {
        if (ParserMatchToken(context, TokenKind::STRING)) {
            return ParserNextToken(context);
        }

        throw ParserError(ParserCurrentToken(context), "expects a string value");
    }

    static auto& consumeNumberToken(ParserContext& context)
    {
        if (ParserMatchToken(context, TokenKind::NUMBER)) {
            return ParserNextToken(context);
        }

        throw ParserError(ParserCurrentToken(context), "expects a numeric value");
    }

    static auto& consumeRegisterNumber(ParserContext& context)
    {
        if (ParserConsumeToken(context, TokenKind::CURRENCY)) {
            auto& number_token = consumeNumberToken(context);

            if (number_token.number > MAX_REGISTERS) {
                throw ParserError(number_token, "invalid register index");
            }

            return number_token;
        }

        throw ParserError(ParserCurrentToken(context), "expects register");
    }

    static void consumeCommaToken(ParserContext& context)
    {
        if (!ParserConsumeToken(context, TokenKind::COMMA)) {
            throw ParserError(ParserCurrentToken(context), "unexpected token");
        }
    }

    static auto& consumeImmediateNumber(ParserContext& context, bool use_comma)
    {
        if (use_comma) {
            consumeCommaToken(context);
        }

        auto& number_token = consumeNumberToken(context);

        if (number_token.number > MAX_IMMEDIATE) {
            throw ParserError(number_token, "immediate value is too big");
        }

        return number_token;
    }

    static auto consumeRegisterValue(ParserContext& context, bool use_comma)
    {
        if (use_comma) {
            consumeCommaToken(context);
        }

        if (ParserMatchToken(context, TokenKind::IDENTIFIER)) {
            return std::make_pair(RegisterValue::LABEL, ParserNextToken(context));
        }

        if (ParserMatchToken(context, TokenKind::CURRENCY)) {
            return std::make_pair(RegisterValue::REGISTER, consumeRegisterNumber(context));
        }

        return std::make_pair(RegisterValue::IMMEDIATE, consumeImmediateNumber(context, false));
    }

    static void parseAssemblyLabel(ParserContext& context, std::vector<NodePtr>& nodes, Token& identifier)
    {
        auto assembly_node = std::make_shared<SimpleNode>(NodeType::LABEL, identifier);

        nodes.push_back(assembly_node);
    }

    static void parseAssemblyEmbed(ParserContext& context, std::vector<NodePtr>& nodes)
    {
        auto string_token = consumeStringToken(context);
        auto assembly_node = std::make_shared<SimpleNode>(NodeType::EMBED, string_token);

        nodes.push_back(assembly_node);
    }

    static void parseAssemblyZero(ParserContext& context, std::vector<NodePtr>& nodes)
    {
        auto number_token = consumeNumberToken(context);
        auto assembly_node = std::make_shared<SimpleNode>(NodeType::ARRAYZ, number_token);

        nodes.push_back(assembly_node);
    }

    template<typename T>
    static auto parseAssemblyNumber(ParserContext& context, std::vector<T>& output)
    {
        auto number_token = ParserNextToken(context);

        output.push_back(number_token.number);
    }

    template<typename T>
    static void parseAssemblyString(ParserContext& context, std::vector<T>& output)
    {
        auto string_token = ParserNextToken(context);

        for (char character : string_token.text) {
            output.push_back(character);
        }
    }

    template<typename T>
    static void parseAssemblyArray(ParserContext& context, std::vector<NodePtr>& nodes)
    {
        auto array_buffer = std::make_shared<T>();

        while (ParserHasNext(context)) {
            if (!array_buffer->values.empty() && !ParserConsumeToken(context, TokenKind::COMMA)) {
                break;
            }

            if (ParserMatchToken(context, TokenKind::NUMBER)) {
                parseAssemblyNumber(context, array_buffer->values);
                continue;
            }

            if (ParserMatchToken(context, TokenKind::STRING)) {
                parseAssemblyString(context, array_buffer->values);
                continue;
            }

            throw ParserError(ParserCurrentToken(context), "unexpected token");
        }

        if (array_buffer->values.empty()) {
            throw ParserError(ParserCurrentToken(context), "missing values for array of bytes");
        }

        nodes.push_back(array_buffer);
    }

    static void createInstructionNode(std::vector<NodePtr>& nodes, Opcode opcode)
    {
        nodes.push_back(std::make_shared<InstructionNode>(opcode));
    }

    static void createInstructionNode(std::vector<NodePtr>& nodes, Opcode opcode, uint8_t left, uint8_t right)
    {
        nodes.push_back(std::make_shared<RInstructionNode>(opcode, left, right));
    }

    static void createInstructionNode(std::vector<NodePtr>& nodes, Opcode opcode, uint8_t left, const Token& token)
    {
        nodes.push_back(std::make_shared<LInstructionNode>(opcode, left, token));
    }

    static void createInstructionNode(std::vector<NodePtr>& nodes, Opcode opcode, OpMode mode, uint8_t left, uint32_t right)
    {
        nodes.push_back(std::make_shared<IInstructionNode>(opcode, mode, left, right));
    }

    static auto parseAssemblyInstructionN(ParserContext& context, std::vector<NodePtr>& nodes, Opcode opcode)
    {
        createInstructionNode(nodes, opcode);
    }

    static auto parseAssemblyInstructionR(ParserContext& context, std::vector<NodePtr>& nodes, Opcode opcode)
    {
        auto left_token = consumeRegisterNumber(context);

        createInstructionNode(nodes, opcode, left_token.number, 0);
    }

    static auto parseAssemblyInstructionV(ParserContext& context, std::vector<NodePtr>& nodes, Opcode opcode)
    {
        auto [ value_type, value_token ] = consumeRegisterValue(context, false);

        if (value_type == RegisterValue::LABEL) {
            return createInstructionNode(nodes, opcode, 0, value_token);
        }

        if (value_type == RegisterValue::REGISTER) {
            return createInstructionNode(nodes, opcode, OpMode::REGISTER, value_token.number, 0);
        }

        return createInstructionNode(nodes, opcode, OpMode::IMMEDIATE, 0, value_token.number);
    }

    static auto parseAssemblyInstructionRI(ParserContext& context, std::vector<NodePtr>& nodes, Opcode opcode)
    {
        auto left_token = consumeRegisterNumber(context);
        auto right_token = consumeImmediateNumber(context, true);

        return createInstructionNode(nodes, opcode, OpMode::IMMEDIATE, left_token.number, right_token.number);
    }

    static auto parseAssemblyInstructionRV(ParserContext& context, std::vector<NodePtr>& nodes, Opcode opcode)
    {
        auto left_token = consumeRegisterNumber(context);
        auto right_token = consumeRegisterValue(context, true);

        if (right_token.first == RegisterValue::LABEL) {
            return createInstructionNode(nodes, opcode, left_token.number, right_token.second);
        }

        if (right_token.first == RegisterValue::REGISTER) {
            return createInstructionNode(nodes, opcode, OpMode::REGISTER, left_token.number, right_token.second.number);
        }

        return createInstructionNode(nodes, opcode, OpMode::IMMEDIATE, left_token.number, right_token.second.number);
    }

    static void parseAssemblyInstruction(ParserContext& context, std::vector<NodePtr>& nodes, const std::string& identifier)
    {
        if (!kAssemblyInstructions.contains(identifier)) {
            throw ParserError(ParserCurrentToken(context), "unknown instruction");
        }

        switch (kAssemblyInstructions.at(identifier)) {
            #define OPCASE(O, C) case O: C(context, nodes, O); break;
            #define OPCODE(O, T) OPCASE(OP_##O, parseAssemblyInstruction##T)
            #include "Sources/Machine/opcodes.def"
            #undef OPCODE
            #undef OPCASE
        }
    }

    static auto convertIdentifier(std::string identifier_string)
    {
        for (char& character : identifier_string) {
            character = std::toupper(character);
        }

        return identifier_string;
    }

    std::vector<NodePtr> ParseAssemblyTokens(const std::vector<Token>& tokens)
    {
        auto parser_nodes = std::vector<NodePtr>();
        auto parser_context = ParserContext(tokens, 0);

        while (ParserHasNext(parser_context)) {
            auto identifier_token = ParserNextToken(parser_context);

            if (identifier_token.kind != TokenKind::IDENTIFIER) {
                throw ParserError(identifier_token, "unexpected token");
            }

            if (ParserConsumeToken(parser_context, TokenKind::COLON)) {
                parseAssemblyLabel(parser_context, parser_nodes, identifier_token);
                continue;
            }

            auto identifier_string = convertIdentifier(identifier_token.text);

            if (identifier_string == "EMBED") {
                parseAssemblyEmbed(parser_context, parser_nodes);
                continue;
            }

            if (identifier_string == "DZ") {
                parseAssemblyZero(parser_context, parser_nodes);
                continue;
            }

            if (identifier_string == "DB") {
                parseAssemblyArray<ByteArrayNode>(parser_context, parser_nodes);
                continue;
            }

            if (identifier_string == "DW") {
                parseAssemblyArray<WordArrayNode>(parser_context, parser_nodes);
                continue;
            }

            parseAssemblyInstruction(parser_context, parser_nodes, identifier_string);
        }

        return parser_nodes;
    }
}
