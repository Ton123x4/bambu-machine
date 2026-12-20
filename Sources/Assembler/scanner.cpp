// Don't judge me.

#include "scanner.h"
#include "token.h"

#include "Sources/Utility/utility.h"

#include <cctype>
#include <cstdint>
#include <format>
#include <functional>
#include <string>
#include <vector>

namespace Bambu
{
    struct ScannerContext {
        std::vector<uint8_t>& source;
        TokenLocation position;
        std::uint32_t offset;
    };

    static bool scannerHasNext(ScannerContext& context)
    {
        return context.offset < context.source.size();
    }

    static char scannerPeekChar(ScannerContext& context)
    {
        if (scannerHasNext(context)) {
            return context.source.at(context.offset);
        }

        return 0;
    }

    static char scannerNextChar(ScannerContext& context)
    {
        if (scannerHasNext(context)) {
            auto character = context.source.at(context.offset++);

            if (character == '\n') {
                context.position.line++;
            }

            return character;
        }

        return 0;
    }

    static void scannerReadCustomNumber(ScannerContext& context, std::string& output, std::function<bool(char)> check_number)
    {
        while (scannerHasNext(context)) {
            char character = scannerPeekChar(context);

            if (!check_number(character)) {
                break;
            }

            output.push_back(scannerNextChar(context));
        }

        if (output.empty()) {
            throw ScannerError(context.position, "unexpected character");
        }
    }

    static auto scannerReadNumber(ScannerContext& context, char initial)
    {
        auto number_string = std::string(1, initial);

        scannerReadCustomNumber(context, number_string, [number_string](char character) {
            return std::isdigit(character);
        });

        return strtol(number_string.c_str(), nullptr, 10);
    }

    static auto scannerReadHexadecimal(ScannerContext& context)
    {
        auto number_string = std::string();

        scannerReadCustomNumber(context, number_string, [number_string](char character) {
            return std::isxdigit(character);
        });

        return strtol(number_string.c_str(), nullptr, 16);
    }

    static auto scannerReadOctal(ScannerContext& context, char initial)
    {
        auto number_string = std::string(1, initial);

        scannerReadCustomNumber(context, number_string, [number_string](char character) {
            if (number_string.size() == 3) {
                return false;
            }

            return std::isdigit(character) == 1;
        });

        return strtol(number_string.c_str(), nullptr, 8);
    }

    static char scannerReadEscape(ScannerContext& context)
    {
        auto character = scannerNextChar(context);

        switch (character) {
            case 'a':
            {
                return '\a';
            }

            case 'b':
            {
                return '\b';
            }

            case 'e':
            {
                return '\e';
            }

            case 'f':
            {
                return '\f';
            }

            case 'n':
            {
                return '\n';
            }

            case 'r':
            {
                return '\r';
            }

            case 't':
            {
                return '\t';
            }

            case 'v':
            {
                return '\v';
            }

            default:
            {
                if (std::isdigit(character)) {
                    return scannerReadOctal(context, character);
                }

                return character;
            }
        }
    }

    static auto scannerReadString(ScannerContext& context)
    {
        std::string string_buffer;

        while (scannerHasNext(context)) {
            auto character = scannerNextChar(context);

            if (character == '"') {
                return string_buffer;
            }

            if (character == '\\') {
                character = scannerReadEscape(context);
            }

            string_buffer.push_back(character);
        }

        throw ScannerError(context.position, "unterminated string");
    }

    static bool scannerIsIdentifier(char character)
    {
        return std::isalnum(character) || character == '_' || character == '.';
    }

    static auto scannerReadIdentifier(ScannerContext& context, char initial)
    {
        auto identifier = std::string(1, initial);

        while (scannerHasNext(context)) {
            char character = scannerPeekChar(context);

            if (!scannerIsIdentifier(character)) {
                break;
            }

            identifier.push_back(scannerNextChar(context));
        }

        return identifier;
    }

    static void scannerMainLoop(ScannerContext& context, std::vector<Token>& tokens)
    {
        bool comment_mode = false;

        while (scannerHasNext(context)) {
            auto position = context.position;
            auto character = scannerNextChar(context);

            if (character == '\n') {
                comment_mode = false;
                continue;
            }

            if (comment_mode) {
                continue;
            }

            switch (character) {
                case ' ':
                case '\t':
                case '\n':
                case '\r':
                    break;

                case ';':
                {
                    comment_mode = true;
                    break;
                }

                case '$':
                {
                    tokens.emplace_back(TokenKind::CURRENCY, position);
                    break;
                }

                case ',':
                {
                    tokens.emplace_back(TokenKind::COMMA, position);
                    break;
                }

                case ':':
                {
                    tokens.emplace_back(TokenKind::COLON, position);
                    break;
                }

                case '(':
                {
                    tokens.emplace_back(TokenKind::OPEN, position);
                    break;
                }

                case ')':
                {
                    tokens.emplace_back(TokenKind::CLOSE, position);
                    break;
                }

                case '"':
                {
                    tokens.emplace_back(TokenKind::STRING, position, 0, scannerReadString(context));
                    break;
                }

                case '#':
                {
                    tokens.emplace_back(TokenKind::NUMBER, position, scannerReadHexadecimal(context));
                    break;
                }

                default:
                {
                    if (std::isdigit(character)) {
                        tokens.emplace_back(TokenKind::NUMBER, position, scannerReadNumber(context, character));
                    }
                    else if (scannerIsIdentifier(character)) {
                        tokens.emplace_back(TokenKind::IDENTIFIER, position, 0, scannerReadIdentifier(context, character));
                    }
                    else {
                        throw ScannerError(position, std::format("unknown character: '{}'", character));
                    }

                    break;
                }
            }
        }
    }

    std::vector<Token> ScanAssemblyFile(const std::string& input_path)
    {
        auto input_bytes = Bambu::LoadBinaryFile(input_path);

        if (!input_bytes.has_value()) {
            throw ScannerError(std::format("failed to read input file: {}", input_path));
        }

        auto output_tokens = std::vector<Token>();
        auto scanner_position = TokenLocation(input_path, 1);
        auto scanner_context = ScannerContext(input_bytes.value(), scanner_position, 0);

        scannerMainLoop(scanner_context, output_tokens);

        return output_tokens;
    }
}
