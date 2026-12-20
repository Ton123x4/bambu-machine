#include "codegen.h"
#include "nodes.h"
#include "token.h"

#include "Sources/Machine/opcodes.h"
#include "Sources/Utility/filesystem.h"
#include "Sources/Utility/utility.h"

#include <cstdint>
#include <format>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_map>

namespace Bambu
{
    struct CodeGenPending {
        const Token& token;
        uint32_t offset;
    };

    struct CodeGenContext {
        const std::vector<NodePtr>& nodes;
        const std::string& directory;
        std::vector<char>& output;
        std::vector<CodeGenPending> unresolved;
        std::unordered_map<std::string, uint32_t> references;
    };

    static void createAddressLabel(CodeGenContext& context, const SimpleNode* node)
    {
        if (context.references.contains(node->value.text)) {
            throw CodeGenError(node->value.location, "address label redefined");
        }

        context.references[node->value.text] = context.output.size();
    }

    static void embedBinaryFile(CodeGenContext& context, const SimpleNode* node)
    {
        auto content_path = CreateFilePath(context.directory, node->value.text);
        auto content_bytes = LoadBinaryFile(content_path.string());

        if (!content_bytes.has_value()) {
            throw CodeGenError(node->value.location, "failed to read input file");
        }

        context.output.insert(context.output.end(), content_bytes->begin(), content_bytes->end());
    }

    static void generateArrayOfBytes(CodeGenContext& context, const SimpleNode* node)
    {
        if (node->value.number > 0xFFFF) {
            throw CodeGenError(node->value.location, "tried to pre-allocate too many bytes");
        }

        for (int index = 0; index < node->value.number; index++) {
            context.output.push_back(0);
        }
    }

    static void outputArrayBytes(CodeGenContext& context, const ByteArrayNode* node)
    {
        context.output.insert(context.output.end(), node->values.begin(), node->values.end());
    }

    static void outputArrayBytes(CodeGenContext& context, uint8_t* bytes, int length)
    {
        for (int index = 0; index < length; index++) {
            context.output.push_back(bytes[index]);
        }
    }

    static void outputArrayBytes(CodeGenContext& context, const WordArrayNode* node)
    {
        for (int index = 0; index < node->values.size(); index++) {
            outputArrayBytes(context, (uint8_t*)&node->values.at(index), 2);
        }
    }

    static void outputInstruction(CodeGenContext& context, Instruction& instruction)
    {
        auto bytes = reinterpret_cast<uint8_t*>(&instruction);
        auto length = sizeof(instruction);

        for (int index = 0; index < length; index++) {
            context.output.push_back(bytes[index]);
        }

        // printf("INSTRUCTION: %u %u %u %u\n", instruction.opcode, instruction.left, instruction.right, instruction.value);
    }

    static void generateInstruction(CodeGenContext& context, const InstructionNode* node)
    {
        Instruction instruction = {};

        instruction.opcode = node->opcode;

        outputInstruction(context, instruction);
    }

    static void generateInstruction(CodeGenContext& context, const RInstructionNode* node)
    {
        Instruction instruction = {};

        instruction.opcode = node->opcode;
        instruction.opmode = OpMode::REGISTER;
        instruction.left = node->left;
        instruction.right = node->right;

        outputInstruction(context, instruction);
    }

    static void generateInstruction(CodeGenContext& context, const IInstructionNode* node)
    {
        Instruction instruction = {};

        instruction.opcode = node->opcode;
        instruction.opmode = node->mode;
        instruction.left = node->left;

        if (node->mode == OpMode::REGISTER) {
            instruction.right = node->value;
        }
        else {
            instruction.value = node->value;
        }

        outputInstruction(context, instruction);
    }

    static void generateInstruction(CodeGenContext& context, const LInstructionNode* node)
    {
        Instruction instruction = {};

        instruction.opcode = node->opcode;
        instruction.opmode = OpMode::IMMEDIATE;
        instruction.left = node->left;

        if (context.references.contains(node->value.text)) {
            instruction.value = context.references.at(node->value.text);
        }
        else {
            context.unresolved.emplace_back(node->value, context.output.size());
        }

        outputInstruction(context, instruction);
    }

    static void resolveReferences(CodeGenContext& context)
    {
        for (const auto& reference : context.unresolved) {
            if (!context.references.contains(reference.token.text)) {
                throw CodeGenError(reference.token.location, "unresolved reference");
            }

            auto output_bytes = context.output.data();
            auto instruction = reinterpret_cast<Instruction*>(output_bytes + reference.offset);

            // printf("Position: %d\n", context.references.at(reference.token.text));

            instruction->value = context.references.at(reference.token.text);
        }
    }

    static std::vector<char> generateBinaryCode(const std::vector<NodePtr>& nodes, const std::string& project_dir)
    {
        auto program_output = std::vector<char>();
        auto program_context = CodeGenContext(nodes, project_dir, program_output);

        for (const auto& node : nodes) {
            switch (node->type) {
                case NodeType::LABEL:
                {
                    createAddressLabel(program_context, reinterpret_cast<SimpleNode*>(node.get()));
                    break;
                }

                case NodeType::EMBED:
                {
                    embedBinaryFile(program_context, reinterpret_cast<SimpleNode*>(node.get()));
                    break;
                }

                case NodeType::ARRAYZ:
                {
                    generateArrayOfBytes(program_context, reinterpret_cast<SimpleNode*>(node.get()));
                    break;
                }

                case NodeType::ARRAYB:
                {
                    outputArrayBytes(program_context, reinterpret_cast<ByteArrayNode*>(node.get()));
                    break;
                }

                case NodeType::ARRAYW:
                {
                    outputArrayBytes(program_context, reinterpret_cast<WordArrayNode*>(node.get()));
                    break;
                }

                case Bambu::NodeType::INSTRUCTION:
                {
                    generateInstruction(program_context, reinterpret_cast<InstructionNode*>(node.get()));
                    break;
                }

                case Bambu::NodeType::RINSTRUCTION:
                {
                    generateInstruction(program_context, reinterpret_cast<RInstructionNode*>(node.get()));
                    break;
                }

                case Bambu::NodeType::IINSTRUCTION:
                {
                    generateInstruction(program_context, reinterpret_cast<IInstructionNode*>(node.get()));
                    break;
                }

                case Bambu::NodeType::LINSTRUCTION:
                {
                    generateInstruction(program_context, reinterpret_cast<LInstructionNode*>(node.get()));
                    break;
                }

                default:
                {
                    throw CodeGenError("an unexpected node type found, this is an internal error!");
                }
            }
        }

        resolveReferences(program_context);

        return program_output;
    }

    void GenerateBinaryFile(const std::vector<NodePtr>& nodes, const std::string& project_dir, const std::string& output_file)
    {
        auto output_bytes = generateBinaryCode(nodes, project_dir);
        auto output_stream = std::ofstream(output_file, std::ios::binary);

        if (output_stream.fail()) {
            throw CodeGenError(std::format("failed to create output file: '{}'", output_file));
        }

        output_stream.write(output_bytes.data(), output_bytes.size());
    }
}
