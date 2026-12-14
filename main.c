#define STB_IMAGE_IMPLEMENTATION

#include "stb_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>


void gray_to_ascii(const unsigned char *gray, int width, int height, int cols, int rows, char *out)
{
    const char *ramp = " .:-=+*#%@";
    int len = strlen(ramp);

    float cell_w = (float)width / cols;
    float cell_h = cell_w * 2;

    int pos = 0;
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
            int value = sum / count;
            int index = value * (len - 1) / 255;
            out[pos++] = ramp[index];
        }
        out[pos++] = '\n';
    }
    out[pos] = '\0';
}


void grid_size(int width, int height, int *cols, int *rows)
{
    // Downscaling!
    // Terminal characters are about twice as tall as they are wide, so each block is twice as tall as it is wide.
    *cols = 100;
    if (*cols > width) {
        *cols = width;   // can't have more columns than pixels
    }
    float cell_w = (float)width / *cols;
    float cell_h = cell_w * 2;
    *rows = (int)(height / cell_h);
    if (*rows < 1) {
        *rows = 1;
    }
}


int ends_with(const char *s, const char *suffix)
{
    size_t s_len = strlen(s);
    size_t suffix_len = strlen(suffix);
    if (suffix_len > s_len) {
        return 0;
    }
    return _stricmp(s + s_len - suffix_len, suffix) == 0;
}


int show_image(const char *path)
{
    int width, height, channels;
    unsigned char *pixels = stbi_load(path, &width, &height, &channels, 3);

    if (pixels == NULL) {
        fprintf(stderr, "Error loading image: %s\n", stbi_failure_reason());
        return 1;
    }

    printf("Loaded image: %s\n", path);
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

    int cols, rows;
    grid_size(width, height, &cols, &rows);

    char *out = malloc(rows * (cols + 1) + 1);

    if (out == NULL) {
        fprintf(stderr, "Error allocating memory for output\n");
        stbi_image_free(pixels);
        free(gray);
        return 1;
    }

    gray_to_ascii(gray, width, height, cols, rows, out);
    fputs(out, stdout);

    stbi_image_free(pixels);
    free(gray);
    free(out);

    return 0;
}


BOOL WINAPI on_ctrl_c(DWORD event)
{
    if (event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT) {
        const char *show_cursor = "\x1b[?25h\n";
        DWORD written;
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), show_cursor, (DWORD)strlen(show_cursor), &written, NULL);
    }
    return FALSE;
}


int play_video(const char *path)
{
    int width = 480;
    int height = 360;
    int frame_size = width * height;

    int cols, rows;
    grid_size(width, height, &cols, &rows);

    unsigned char *gray = malloc(frame_size);
    char *out = malloc(rows * (cols + 1) + 1);

    if (gray == NULL || out == NULL) {
        fprintf(stderr, "Error allocating memory for video frames\n");
        free(gray);
        free(out);
        return 1;
    }

    char command[1024];
    snprintf(command, sizeof command,
             "ffmpeg -loglevel quiet -re -i \"%s\" -f rawvideo -pix_fmt gray -", path);

    FILE *video = _popen(command, "rb");

    if (video == NULL) {
        fprintf(stderr, "Error starting ffmpeg\n");
        free(gray);
        free(out);
        return 1;
    }

    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD original_mode = 0;
    int is_console = GetConsoleMode(console, &original_mode);
    if (is_console) {
        SetConsoleMode(console, original_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }

    SetConsoleCtrlHandler(on_ctrl_c, TRUE);
    setvbuf(stdout, NULL, _IOFBF, rows * (cols + 2) + 64);

    fputs("\x1b[2J\x1b[?25l", stdout);

    int frames = 0;
    while (fread(gray, 1, frame_size, video) == (size_t)frame_size) {
        gray_to_ascii(gray, width, height, cols, rows, out);
        fputs("\x1b[H", stdout);
        fputs(out, stdout);
        fflush(stdout);
        frames++;
    }

    fputs("\x1b[?25h", stdout);
    fflush(stdout);
    if (is_console) {
        SetConsoleMode(console, original_mode);
    }

    _pclose(video);
    free(gray);
    free(out);

    if (frames == 0) {
        fprintf(stderr, "No frames read. Is ffmpeg installed and on your PATH?\n");
        return 1;
    }

    fprintf(stderr, "Played %d frames\n", frames);
    return 0;
}


int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <image or video>\n", argv[0]);
        return 1;
    }

    if (ends_with(argv[1], ".mp4")) {
        return play_video(argv[1]);
    }

    return show_image(argv[1]);
}
