#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include <stdio.h>


int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <image>\n", argv[0]);
        return 1;
    }

    int width, height, channels;
    unsigned char *pixels = stbi_load(argv[1], &width, &height, &channels, 0);

    if (pixels == NULL) {
        fprintf(stderr, "Error loading image: %s\n", stbi_failure_reason());
        return 1;
    }

    printf("Loaded image: %s\n", argv[1]);
    printf("Width: %d, Height: %d, Channels: %d\n", width, height, channels);

    stbi_image_free(pixels);
    return 0;
}