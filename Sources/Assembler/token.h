#pragma once

#include <cstdint>
#include <string>

namespace Bambu
{
    enum struct TokenKind {
        UNKNWON,
        CURRENCY,
        COMMA,
        COLON,
        OPEN,
        CLOSE,
        NUMBER,
        STRING,
        IDENTIFIER
    };

    struct TokenLocation {
        std::string file;
        std::uint32_t line;
    };

    struct Token {
        TokenKind kind;
        TokenLocation location;
        std::uint32_t number;
        std::string text;
    };
}
