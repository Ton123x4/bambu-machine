// This is my custom pixel format for 8-bit color mode.
// It was developt to reproduce more colors than the standard 8-bit color mode.
// I hope it works.

#pragma once

#define BAMBU_TINT(X) (X * 16)
#define BAMBU_COLOR(X, Y) ((X * 69) + Y)

#define BAMBU_PIXEL_TINT(X) BAMBU_TINT((X & 0b00000011));
#define BAMBU_PIXEL_RED(X, Y) BAMBU_COLOR(((Y & 0b00001100) >> 2), X);
#define BAMBU_PIXEL_GREEN(X, Y) BAMBU_COLOR(((Y & 0b00110000) >> 4), X);
#define BAMBU_PIXEL_BLUE(X, Y) BAMBU_COLOR(((Y & 0b11000000) >> 6), X);
