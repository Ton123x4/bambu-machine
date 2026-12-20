#include "processor.h"
#include "parser.h"
#include "scanner.h"
#include "token.h"

#include "Sources/Machine/registers.h"
#include "Sources/Utility/filesystem.h"

#include <filesystem>
#include <format>
#include <string>
#include <unordered_map>
#include <vector>

namespace Bambu
{
    using ProcessorConstants = std::unordered_map<std::string, Token>;

    struct ProcessorContext {
        const std::string& directory;
        ParserContext& parser;
    };

    static void processIncludeDirective(ProcessorContext& context, std::vector<Token>& output)
    {
        if (!ParserMatchToken(context.parser, TokenKind::STRING)) {
            throw ProcessorError(ParserCurrentToken(context.parser), "expects a file name");
        }

        auto string_token = ParserNextToken(context.parser);
        auto source_path = CreateFilePath(context.directory, string_token.text);
        auto source_tokens = ScanAssemblyFile(source_path.string());

        output.insert(output.end(), source_tokens.begin(), source_tokens.end());
    }

    static void processConstantDirective(ProcessorContext& context, ProcessorConstants& constants)
    {
        if (!ParserMatchToken(context.parser, TokenKind::IDENTIFIER)) {
            throw ProcessorError(ParserCurrentToken(context.parser), "expects constant identifier");
        }

        auto identifier_token = ParserNextToken(context.parser);

        if (!ParserHasNext(context.parser)) {
            throw ProcessorError(ParserCurrentToken(context.parser), std::format("missing value for constant '{}'.", identifier_token.text));
        }

        auto value_token = ParserNextToken(context.parser);

        if (constants.contains(identifier_token.text)) {
            throw ProcessorError(ParserCurrentToken(context.parser), std::format("constant redefined '{}'.", identifier_token.text));
        }

        constants[identifier_token.text] = value_token;
    }

    static void createRegisterConstants(ProcessorConstants& constants)
    {
        constants["I"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_I);
        constants["A"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_A);
        constants["B"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_B);
        constants["C"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_C);
        constants["D"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_D);
        constants["X"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_X);
        constants["Y"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_Y);
        constants["Z"] = Token(TokenKind::NUMBER, {}, BAMBU_REGISTER_Z);
    }

    static auto processSourceTokens(const std::string& project_dir, std::vector<Token>& tokens, bool index_only)
    {
        auto processor_parser = ParserContext(tokens, 0);
        auto processor_context = ProcessorContext(project_dir, processor_parser);
        auto processor_constants = ProcessorConstants();
        auto processor_tokens = std::vector<Token>();

        bool processor_reprocess = false;

        if (index_only == false) {
            createRegisterConstants(processor_constants);
        }

        while (ParserHasNext(processor_context.parser)) {
            auto token = ParserNextToken(processor_context.parser);

            if (token.kind == TokenKind::IDENTIFIER) {
                if (token.text == ".include") {
                    processIncludeDirective(processor_context, processor_tokens);
                    processor_reprocess = true;
                    continue;
                }

                if (token.text == ".constant") {
                    processConstantDirective(processor_context, processor_constants);
                    continue;
                }

                if (processor_constants.contains(token.text)) {
                    token = processor_constants.at(token.text);
                }
            }

            processor_tokens.push_back(token);
        }

        tokens = processor_tokens;

        return processor_reprocess;
    }

    std::vector<Token> ProcessAssemblyFile(const std::string& project_dir, const std::string& input_file, bool index_only)
    {
        auto source_tokens = ScanAssemblyFile(input_file);

        while (processSourceTokens(project_dir, source_tokens, index_only));

        return source_tokens;
    }
}
