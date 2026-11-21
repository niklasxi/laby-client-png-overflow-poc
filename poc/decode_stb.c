#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

int main(int argc, char **argv) {
    if (argc != 3 || (strcmp(argv[2], "8") && strcmp(argv[2], "16"))) {
        fprintf(stderr, "usage: %s fixture.png 8|16\n", argv[0]);
        return 2;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) { perror("fopen"); return 2; }
    if (fseek(file, 0, SEEK_END) != 0) { perror("fseek"); fclose(file); return 2; }
    long length = ftell(file);
    if (length <= 0 || length > INT_MAX) {
        fprintf(stderr, "invalid or oversized input\n");
        fclose(file);
        return 2;
    }
    rewind(file);
    unsigned char *bytes = malloc((size_t)length);
    if (!bytes) { perror("malloc"); fclose(file); return 2; }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        fprintf(stderr, "could not read input\n");
        free(bytes);
        fclose(file);
        return 2;
    }
    fclose(file);

    int width = 0, height = 0, channels = 0;
    int result = 0;
    if (strcmp(argv[2], "16") == 0) {
        stbi_us *pixels = stbi_load_16_from_memory(bytes, (int)length,
                                                     &width, &height, &channels, 4);
        printf("16-bit RGBA decode: %s (%d x %d; source channels %d)\n",
               pixels ? "success" : stbi_failure_reason(), width, height, channels);
        result = pixels ? 0 : 1;
        stbi_image_free(pixels);
    } else {
        stbi_uc *pixels = stbi_load_from_memory(bytes, (int)length,
                                               &width, &height, &channels, 4);
        printf("8-bit RGBA decode: %s (%d x %d; source channels %d)\n",
               pixels ? "success" : stbi_failure_reason(), width, height, channels);
        result = pixels ? 0 : 1;
        stbi_image_free(pixels);
    }
    free(bytes);
    return result;
}
