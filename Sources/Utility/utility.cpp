#include "utility.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>

namespace Bambu
{
    OptionalData LoadBinaryFile(const std::string& file_name)
    {
        auto file_size = GetFileSize(file_name);
        auto file_stream = std::ifstream(file_name, std::ios::binary);

        if (file_stream.fail()) {
            return std::nullopt;
        }

        auto file_content = std::vector<uint8_t>(file_size);

        file_stream.read((char*)file_content.data(), file_content.size());
        file_stream.close();

        return file_content;
    }

    bool CheckFileExists(const std::string& file_name)
    {
        return std::filesystem::is_regular_file(file_name);
    }

    int GetFileSize(const std::string& file_name)
    {
        if (CheckFileExists(file_name)) {
            return std::filesystem::file_size(file_name);
        }

        return 0;
    }

    short GetStringCodepoint(const char* string_bytes, int string_index)
    {
        return ParseStringCodepoint(string_bytes, string_index);
    }

    short ParseStringCodepoint(const char* string_bytes, int& string_index)
    {
        // Source: https://www.geeksforgeeks.org/c/c-program-to-determine-the-unicode-code-point-at-a-given-index/

        uint8_t character = string_bytes[string_index++];

        if (character <= 0x7F) {
            return character;
        }

        short codepoint = -1;
        char length = 0;

        if (character >= 0xC2 && character <= 0xDF){
            codepoint = character & 0x1F;
            length = 1;
        }
        else if (character >= 0xE0 && character <= 0xEF){
            codepoint = character & 0x0F;
            length = 2;
        }
        else if (character >= 0xF0 && character <= 0xF4){
            codepoint = character & 0x07;
            length = 3;
        }
        else {
            return codepoint;
        }

        for (int index = 0; index < length; index++){
            auto character = string_bytes[string_index + index];

            if ((character & 0xC0) != 0x80) {
                return codepoint;
            }

            codepoint = (codepoint << 6) | (character & 0x3F);
        }

        string_index += length;

        return codepoint;
    }
}
