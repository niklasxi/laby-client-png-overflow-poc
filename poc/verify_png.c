#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <zlib.h>

#define WIDTH 23171u
#define HEIGHT 23171u
#define OUTPUT_BYTES 65536u
#define MAX_IDAT_BYTES (16u * 1024u * 1024u)

static int read_bytes(FILE *file, void *data, size_t length) {
    if (length == 0) return 1;
    return fread(data, 1, length, file) == length;
}

static int read_u32be(FILE *file, uint32_t *value) {
    unsigned char bytes[4];
    if (!read_bytes(file, bytes, sizeof bytes)) return 0;
    *value = ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
             ((uint32_t)bytes[2] << 8) | bytes[3];
    return 1;
}

static int check_chunk(FILE *file, const char expected_type[4],
                       unsigned char *payload, uint32_t expected_length) {
    uint32_t length, stored_crc;
    char type[4];
    if (!read_u32be(file, &length) || length != expected_length ||
        !read_bytes(file, type, 4) || memcmp(type, expected_type, 4) != 0 ||
        !read_bytes(file, payload, length) || !read_u32be(file, &stored_crc)) return 0;

    uLong computed_crc = crc32(0L, Z_NULL, 0);
    computed_crc = crc32(computed_crc, (const Bytef *)type, 4);
    if (length != 0) computed_crc = crc32(computed_crc, payload, length);
    return stored_crc == (uint32_t)computed_crc;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s fixture.png\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) { perror("fopen"); return EXIT_FAILURE; }
    int ok = 0;
    static const unsigned char signature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    unsigned char observed_signature[8], ihdr[13];
    if (!read_bytes(file, observed_signature, sizeof observed_signature) ||
        memcmp(observed_signature, signature, sizeof signature) != 0 ||
        !check_chunk(file, "IHDR", ihdr, sizeof ihdr)) goto done;

    uint32_t width = ((uint32_t)ihdr[0] << 24) | ((uint32_t)ihdr[1] << 16) |
                     ((uint32_t)ihdr[2] << 8) | ihdr[3];
    uint32_t height = ((uint32_t)ihdr[4] << 24) | ((uint32_t)ihdr[5] << 16) |
                      ((uint32_t)ihdr[6] << 8) | ihdr[7];
    if (width != WIDTH || height != HEIGHT || ihdr[8] != 16 || ihdr[9] != 0 ||
        ihdr[10] != 0 || ihdr[11] != 0 || ihdr[12] != 0) goto done;

    uint32_t idat_length, stored_crc;
    char type[4];
    if (!read_u32be(file, &idat_length) || idat_length == 0 ||
        idat_length > MAX_IDAT_BYTES || !read_bytes(file, type, 4) ||
        memcmp(type, "IDAT", 4) != 0) goto done;
    unsigned char *compressed = malloc(idat_length);
    if (!compressed) goto done;
    if (!read_bytes(file, compressed, idat_length) ||
        !read_u32be(file, &stored_crc)) { free(compressed); goto done; }
    uLong computed_crc = crc32(0L, Z_NULL, 0);
    computed_crc = crc32(computed_crc, (const Bytef *)"IDAT", 4);
    computed_crc = crc32(computed_crc, compressed, idat_length);
    if (stored_crc != (uint32_t)computed_crc ||
        !check_chunk(file, "IEND", NULL, 0) || fgetc(file) != EOF) {
        free(compressed);
        goto done;
    }
    fclose(file);
    file = NULL;

    z_stream stream = {0};
    if (inflateInit(&stream) != Z_OK) { free(compressed); goto done; }
    stream.next_in = compressed;
    stream.avail_in = idat_length;
    unsigned char output[OUTPUT_BYTES] = {0};
    unsigned char zeroes[OUTPUT_BYTES] = {0};
    uint64_t inflated_bytes = 0;
    int result = Z_OK;
    while (result == Z_OK) {
        stream.next_out = output;
        stream.avail_out = OUTPUT_BYTES;
        result = inflate(&stream, Z_NO_FLUSH);
        size_t produced = OUTPUT_BYTES - stream.avail_out;
        if ((result != Z_OK && result != Z_STREAM_END) ||
            memcmp(output, zeroes, produced) != 0 ||
            (produced == 0 && stream.avail_in == 0)) break;
        inflated_bytes += produced;
    }
    uint64_t expected_bytes = (uint64_t)HEIGHT * (WIDTH * 2u + 1u);
    ok = result == Z_STREAM_END && stream.avail_in == 0 &&
         inflated_bytes == expected_bytes;
    inflateEnd(&stream);
    free(compressed);
    if (ok) {
        printf("Valid PNG: %u x %u, 16-bit grayscale; %llu inflated bytes\n",
               WIDTH, HEIGHT, (unsigned long long)inflated_bytes);
    }

done:
    if (!ok) fprintf(stderr, "PNG verification failed\n");
    if (file) fclose(file);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
