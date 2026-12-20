#pragma once

#include "token.h"

#include <exception>
#include <string>
#include <vector>

namespace Bambu
{
    struct ProcessorError : std::exception {
        const TokenLocation position;
        const std::string message;

        explicit ProcessorError(const Token& token, const std::string& message)
            : position(token.location), message(message) {}
    };

    std::vector<Token> ProcessAssemblyFile(const std::string& project_dir, const std::string& input_file, bool index_only);
}
