#include "Sources/Utility/filesystem.h"
#include "codegen.h"
#include "parser.h"
#include "processor.h"
#include "scanner.h"
#include "font_creator.h"

#include "Sources/Utility/arg_iterator.h"

#include <cstdio>
#include <format>

constexpr auto ASSEMBLER_HELP_MESSAGE = R"(
Bambu Assembler Usage

    -i, --input <filename>      Set input file path
    -o, --output <filename>     Set output file path
    -p, --project <dirpath>     Set project directory path
    -d, --direct                Disable predefined register constants
    -h, --help                  This help description

Example:

    bambu-build --input source.asm --output source.bin
    bambu-build --input ./sources/main.asm --project ./sources/

)";

constexpr auto FONT_CREATOR_HELP_MESSAGE = R"(
Bambu Font Creator

    bambu-build font <input> <output>

Example:

    bambu-build font vgarom.txt vgarom.bin

)";

static auto printProjectVersion()
{
    std::printf("Bambu Assembler version v%d.%d.%d\n", FORGE_VERSION_FIRST, FORGE_VERSION_SECOND, FORGE_VERSION_BUILD);
    return 0;
}

static auto printHelpMessage(const char* help_message)
{
    std::printf("%s\n", help_message);
    return 0;
}

static void outputConsoleError(const std::string& title, const std::string& message)
{
    std::fprintf(stderr, "%s: %s\n", title.c_str(), message.c_str());
}

static void outputArgumentWarning(const std::string message)
{
    outputConsoleError("ArgumentWarning", message);
}

static void outputArgumentError(const std::string message)
{
    outputConsoleError("ArgumentError", message);
}

static auto createErrorMessage(const std::optional<Bambu::TokenLocation>& position, const std::string& message)
{
    if (position.has_value()) {
        return std::format("{}:{}: {}", position->file.c_str(), position->line, message.c_str());
    }

    return message;
}

static int handleAssembleCommand(Bambu::ArgumentIterator& arg_iterator)
{
    if (Bambu::ArgumentIteratorConsume(arg_iterator, "help")) {
        return printHelpMessage(ASSEMBLER_HELP_MESSAGE);
    }

    bool index_only = false;

    auto input_file = std::string();
    auto output_file = std::string();
    auto project_dir = std::string("./");

    while (Bambu::ArgumentIteratorHasNext(arg_iterator)) {
        std::string argument = Bambu::ArgumentIteratorNext(arg_iterator);

        if (argument == "-d" || argument == "--direct") {
            index_only = true;
        }
        else if (argument == "-i" || argument == "--input") {
            input_file = Bambu::ArgumentIteratorNext(arg_iterator, "missing input file name");
        }
        else if (argument == "-o" || argument == "--output") {
            output_file = Bambu::ArgumentIteratorNext(arg_iterator, "missing output file name");
        }
        else if (argument == "-p" || argument == "--project") {
            project_dir = Bambu::ArgumentIteratorNext(arg_iterator, "missing project directory path");
        }
        else {
            outputArgumentWarning(std::format("unexpected argument: {}", argument));
        }
    }

    if (input_file.empty()) {
        throw Bambu::ArgumentError("no input file specified");
    }

    if (output_file.empty()) {
        output_file = Bambu::ReplaceExtension(input_file, ".bin").string();
    }

    auto tokens = Bambu::ProcessAssemblyFile(project_dir, input_file, index_only);
    auto nodes = Bambu::ParseAssemblyTokens(tokens);

    Bambu::GenerateBinaryFile(nodes, project_dir, output_file);

    return 0;
}

static int handleFontCommand(Bambu::ArgumentIterator& arg_iterator)
{
    if (Bambu::ArgumentIteratorConsume(arg_iterator, "help")) {
        return printHelpMessage(FONT_CREATOR_HELP_MESSAGE);
    }

    auto input_file = Bambu::ArgumentIteratorNext(arg_iterator, "no input file specified");
    auto output_file = Bambu::ArgumentIteratorNext(arg_iterator, "no output file specified");

    Bambu::FontCreatorCreate(input_file, output_file);

    return 0;
}

int main(int argc, char* argv[])
{
    try {
        auto arg_iterator = Bambu::ArgumentIterator(argv, argc, 1);

        if (Bambu::ArgumentIteratorConsume(arg_iterator, "version")) {
            return printProjectVersion();
        }

        if (Bambu::ArgumentIteratorConsume(arg_iterator, "font")) {
            return handleFontCommand(arg_iterator);
        }

        return handleAssembleCommand(arg_iterator);
    }
    catch (const Bambu::ArgumentError& error)
    {
        outputArgumentError(error.what());
    }
    catch (const Bambu::FontCreatorError& error)
    {
        outputArgumentError(error.what());
    }
    catch (const Bambu::ScannerError& error)
    {
        outputConsoleError("ScannerError", createErrorMessage(error.position, error.message));
    }
    catch (const Bambu::ProcessorError& error)
    {
        outputConsoleError("ProcessorError", createErrorMessage(error.position, error.message));
    }
    catch (const Bambu::ParserError& error)
    {
        outputConsoleError("ParserError", createErrorMessage(error.position, error.message));
    }
    catch (const Bambu::CodeGenError& error)
    {
        outputConsoleError("CodeGenError", createErrorMessage(error.position, error.message));
    }

    return 1;
}
