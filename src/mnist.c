#include <stdio.h>     // FILE, fopen, fread, printf
#include <stdint.h>    // uint32_t (an unsigned int that's exactly 32 bits)
#include "mnist.h"


/* Reads 4 big-endian bytes from f into *out. Returns 1 on success, 0 on failure. */
static int read_be_u32(FILE *f, uint32_t *out) {
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) {      // read 4 bytes into b
        return 0;
    }
    *out = ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2]) << 8 | ((uint32_t)b[3]);
    return 1;
}

int mnist_print_header(const char *path) {
    FILE *f = fopen(path, "rb");             // binary mode!
    if (f == NULL) {
        fprintf(stderr, "Can't open %s. Did you download MNIST into data/?\n", path);
        return -1;
    }

    uint32_t magic, count, rows, cols;
    if (!read_be_u32(f, &magic) || !read_be_u32(f, &count) ||
        !read_be_u32(f, &rows) || !read_be_u32(f, &cols)) {
        fprintf(stderr, "%s: file too short to have a header\n", path);
        fclose(f);
        return -1;
    }

    printf("magic=%u count=%u rows=%u cols=%u\n",
           (unsigned)magic, (unsigned)count, (unsigned)rows, (unsigned)cols);
    fclose(f);
    return 0;
}