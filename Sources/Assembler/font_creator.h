#pragma once

#include <stdexcept>
#include <string>

namespace Bambu
{
    struct FontCreatorError : public std::runtime_error {
        explicit FontCreatorError(const std::string& message)
            : std::runtime_error(message) {}
    };

    void FontCreatorCreate(const std::string& font_text, const std::string& font_output);
}
