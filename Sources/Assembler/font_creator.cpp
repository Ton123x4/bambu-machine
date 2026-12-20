#include "font_creator.h"

#include "Sources/Machine/font.h"

#include <cstdint>
#include <cstring>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace Bambu
{
    static auto convertNumber(const std::string& number_str)
    {
        try {
            return std::stoi(number_str, nullptr, 16);
        }
        catch (const std::invalid_argument&) {
            throw FontCreatorError(std::format("invalid codepoint: {}", number_str));
        }
        catch (const std::out_of_range&) {
            throw FontCreatorError(std::format("invalid codepoint: {}", number_str));
        }
    }

    static auto parseFontToken(std::ifstream& input)
    {
        auto string_buffer = std::string();

        while (!input.eof()) {
            char character = input.get();

            if (std::isspace(character)) {
                if (string_buffer.empty()) {
                    continue;
                }

                break;
            }

            if (!std::isalnum(character)) {
                break;
            }

            string_buffer.push_back(character);
        }

        return string_buffer;
    }

    static auto parseFontCodepoints(std::ifstream& input)
    {
        auto codepoints = std::vector<uint16_t>();

        while (!input.eof()) {
            auto token = parseFontToken(input);

            if (token == "GLYPH" || token.empty()) {
                break;
            }

            codepoints.push_back(convertNumber(token));
        }

        return codepoints;
    }

    static auto parseFontContent(std::ifstream& input)
    {
        auto content = std::vector<uint8_t>();

        while (!input.eof() && content.size() < BAMBU_FONT_SIZE) {
            auto character = input.get();

            if (std::isspace(character)) {
                continue;
            }

            if (character == 'X') {
                content.push_back(1);
                continue;
            }

            content.push_back(0);
        }

        return content;
    }

    static void createFontGlyph(std::ofstream& output, const std::vector<uint16_t>& codepoints, const std::vector<uint8_t>& content)
    {
        auto metadata = new Bambu::FontGlyph();

        for (const auto& codepoint : codepoints) {
            metadata->codepoint = codepoint;

            memcpy(metadata->bitmap, content.data(), content.size());

            output.write((char*)metadata, sizeof(Bambu::FontGlyph));
        }

        delete metadata;
    }

    void FontCreatorCreate(const std::string& input_file, const std::string& output_file)
    {
        auto input_stream = std::ifstream(input_file, std::ios::binary);

        if (input_stream.fail()) {
            throw FontCreatorError(std::format("failed to open input file: {}", input_file));
        }

        auto output_stream = std::ofstream(output_file, std::ios::binary);

        if (output_stream.fail()) {
            throw FontCreatorError(std::format("failed to create output file: {}", input_file));
        }

        while (!input_stream.eof()) {
            auto codepoints = parseFontCodepoints(input_stream);
            auto contents = parseFontContent(input_stream);

            createFontGlyph(output_stream, codepoints, contents);
        }

        input_stream.close();
        output_stream.close();
    }
}
