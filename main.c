#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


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

    // Downscaling!
    // Terminal characters are about twice as tall as they are wide, so each block is twice as tall as it is wide.
    int cols = 100;
    if (cols > width) {
        cols = width;   // can't have more columns than pixels
    }
    float cell_w = (float)width / cols;
    float cell_h = cell_w * 2;
    int rows = (int)(height / cell_h);
    if (rows < 1) {
        rows = 1;
    }

    unsigned char *small = malloc(cols * rows);

    if (small == NULL) {
        fprintf(stderr, "Error allocating memory for downscaled image\n");
        stbi_image_free(pixels);
        free(gray);
        return 1;
    }

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int x0 = (int)(col * cell_w);
            int x1 = (int)((col + 1) * cell_w);
            int y0 = (int)(row * cell_h);
            int y1 = (int)((row + 1) * cell_h);
            if (x1 > width)  x1 = width;
            if (y1 > height) y1 = height;

            // Average every gray pixel in the block.
            long sum = 0;
            int count = 0;
            for (int y = y0; y < y1; y++) {
                for (int x = x0; x < x1; x++) {
                    sum += gray[y * width + x];
                    count++;
                }
            }
            small[row * cols + col] = (unsigned char)(sum / count);
        }
    }

    const char *ramp = " .:-=+*#%@";
    int len = strlen(ramp);

    char *out = malloc(rows * (cols + 1) + 1);

    if (out == NULL) {
        fprintf(stderr, "Error allocating memory for output\n");
        stbi_image_free(pixels);
        free(gray);
        free(small);
        return 1;
    }

    int pos = 0;
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            int index = small[row * cols + col] * (len - 1) / 255;
            out[pos++] = ramp[index];
        }
        out[pos++] = '\n';
    }
    out[pos] = '\0';

    fputs(out, stdout);

    stbi_image_free(pixels);
    free(gray);
    free(small);
    free(out);

    return 0;
}