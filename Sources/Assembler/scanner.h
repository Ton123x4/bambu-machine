#pragma once

#include "token.h"

#include <exception>
#include <optional>
#include <vector>

namespace Bambu
{
    struct ScannerError : public std::exception {
        const std::optional<TokenLocation> position;
        const std::string message;

        explicit ScannerError(const std::string& message)
            : position(std::nullopt), message(message) {}

        explicit ScannerError(TokenLocation position, const std::string& message)
            : position(position), message(message) {}
    };

    std::vector<Token> ScanAssemblyFile(const std::string& input_path);
}
