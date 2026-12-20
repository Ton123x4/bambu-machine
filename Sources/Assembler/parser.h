#pragma once

#include "nodes.h"
#include "token.h"
#include <exception>
#include <vector>

namespace Bambu
{
    struct ParserContext {
        const std::vector<Token>& tokens;
        std::uint32_t index;
    };

    struct ParserError : std::exception {
        const TokenLocation position;
        const std::string message;

        explicit ParserError(const Token& token, const std::string& message)
            : position(token.location), message(message) {}
    };

    bool ParserHasNext(ParserContext& context);

    const Token& ParserCurrentToken(ParserContext& context);

    const Token& ParserPeekToken(ParserContext& context);

    const Token& ParserNextToken(ParserContext& context);

    bool ParserMatchToken(ParserContext& context, TokenKind kind);

    bool ParserConsumeToken(ParserContext& context, TokenKind kind);

    std::vector<NodePtr> ParseAssemblyTokens(const std::vector<Token>& tokens);
}
