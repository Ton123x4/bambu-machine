#pragma once

#include "nodes.h"
#include "token.h"

#include <optional>
#include <vector>

namespace Bambu
{
    struct CodeGenError : std::exception {
        const std::optional<TokenLocation> position;
        const std::string message;

        explicit CodeGenError(const std::string& message)
            : position(std::nullopt), message(message) {}

        explicit CodeGenError(const TokenLocation& position, const std::string& message)
            : position(position), message(message) {}
    };

    void GenerateBinaryFile(const std::vector<NodePtr>& nodes, const std::string& project_dir, const std::string& output_file);
}
