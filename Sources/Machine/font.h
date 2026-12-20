// This implementation is based on my internal project.
// Some modifications were applied to follow this project architecture specification.

#pragma once

#include <cstdint>

#define BAMBU_FONT_WIDTH 8
#define BAMBU_FONT_HEIGHT 14
#define BAMBU_FONT_SIZE BAMBU_FONT_WIDTH * BAMBU_FONT_HEIGHT

namespace Bambu
{
    typedef uint8_t FontMap[BAMBU_FONT_SIZE];

    struct FontGlyph {
        uint16_t codepoint;
        FontMap bitmap;
    };
}
