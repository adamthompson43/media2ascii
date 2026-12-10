#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include <stdio.h>
#include <stdlib.h>


int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <image>\n", argv[0]);
        return 1;
    }

    int width, height, channels;
    unsigned char *pixels = stbi_load(argv[1], &width, &height, &channels, 3);

    if (pixels == NULL) {
        fprintf(stderr, "Error loading image: %s\n", stbi_failure_reason());
        return 1;
    }

    printf("Loaded image: %s\n", argv[1]);
    printf("Width: %d, Height: %d, Channels: %d\n", width, height, channels);

    unsigned char *gray = malloc(width * height);
    
    if (gray == NULL) {
        fprintf(stderr, "Error allocating memory for grayscale image\n");
        stbi_image_free(pixels);
        return 1;
    }

    // Convert each RGB pixel to a single brightness value (0 = black, 255 = white).
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int i = (y * width + x) * 3;   // index of this pixel's red byte
            unsigned char r = pixels[i];
            unsigned char g = pixels[i + 1];
            unsigned char b = pixels[i + 2];

            // Weighted sum: eyes are most sensitive to green, least to blue.
            gray[y * width + x] = (unsigned char)(0.299 * r + 0.587 * g + 0.114 * b);
        }
    }

    // Sanity check: sample a few pixels (0 = black, 255 = white).
    printf("Gray top-left: %d\n", gray[0]);
    printf("Gray centre: %d\n", gray[(height / 2) * width + width / 2]);
    printf("Gray bottom-right: %d\n", gray[width * height - 1]);

    stbi_image_free(pixels);
    free(gray);

    return 0;
}