#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Bambu
{
    using OptionalData = std::optional<std::vector<uint8_t>>;

    OptionalData LoadBinaryFile(const std::string& file_name);

    bool CheckFileExists(const std::string& file_name);

    int GetFileSize(const std::string& file_name);

    short GetStringCodepoint(const char* string_bytes, int string_index);

    short ParseStringCodepoint(const char* string_bytes, int& string_index);
}
