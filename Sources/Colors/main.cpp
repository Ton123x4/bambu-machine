#include "color.h"
#include <cstdio>

int main()
{
    for (unsigned short index = 0; index < 256; index++) {
        auto tint = BAMBU_PIXEL_TINT(index);
        auto red = BAMBU_PIXEL_RED(tint, index);
        auto green = BAMBU_PIXEL_GREEN(tint, index);
        auto blue = BAMBU_PIXEL_BLUE(tint, index);

        printf("\e[48;2;%d;%d;%dm", red, green, blue);
        printf(" %03d ", index);
        printf("\e[0m");

        if ((index + 1) % 4 == 0) {
            printf("\n");
        }
    }

    printf("\n");
}
