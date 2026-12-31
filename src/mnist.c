#include <stdio.h>     // FILE, fopen, fread, printf
#include <stdint.h>    // uint32_t (an unsigned int that's exactly 32 bits)
#include "mnist.h"
#include <stdlib.h>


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

/* Loads an MNIST IDX image file into an N x 784 matrix.
 * Each row is one image (28x28 pixels flattened row by row), scaled to [0, 1].
 * On any error: prints the reason and returns a matrix with data == NULL,
 * so the caller can check and exit cleanly (a bad file is a user error, not a bug). */
Matrix mnist_load_images(const char *path) {
    Matrix empty = {0, 0, NULL};

    /* "rb", not "r": on Windows, text mode rewrites some bytes and corrupts binary data. */
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "Can't open %s. Did you download MNIST into data/?\n", path);
        return empty;
    }

    /* Header: four big-endian uint32s. Each read moves the file cursor
     * forward 4 bytes, so after these calls it sits on the first pixel. */
    uint32_t magic, count, rows, cols;
    if (!read_be_u32(f, &magic) || !read_be_u32(f, &count) ||
        !read_be_u32(f, &rows) || !read_be_u32(f, &cols)) {
        fprintf(stderr, "%s: file too short to have a header\n", path);
        fclose(f);
        return empty;
    }

    /* 2051 identifies an image file (labels use 2049). */
    if (magic != 2051) {
        fprintf(stderr, "%s: magic number is %u, expected 2051 (is this a label file?)\n",
                path, (unsigned)magic);
        fclose(f);
        return empty;
    }

    /* Never trust sizes from the file: buf below holds exactly 784 bytes, so
     * any other size would overflow it. The cast makes the multiply happen in
     * size_t, so it can't overflow in uint32_t first. */
    size_t pixels = (size_t)rows * cols;
    if (pixels != 784) {
        fprintf(stderr, "%s: images are %ux%u, expected 28x28\n",
                path, (unsigned)rows, (unsigned)cols);
        fclose(f);
        return empty;
    }

    Matrix x = mat_create(count, pixels);

    /* Read one image at a time into a small reused buffer, instead of
     * allocating a second 47 MB buffer for the whole file. */
    unsigned char buf[784];

    for (size_t i = 0; i < count; ++i) {
        if (fread(buf, 1, pixels, f) != pixels) {
            fprintf(stderr, "%s: file ended early at image %zu of %u\n",
                    path, i, (unsigned)count);
            mat_free(&x);
            fclose(f);
            return empty;
        }
        /* Pixels are 0-255; the network trains better on 0-1.
         * 255.0f (not 255) forces float division. Integer division would
         * turn every pixel except pure white into 0. */
        for (size_t j = 0; j < pixels; ++j) {
            x.data[i * pixels + j] = buf[j] / 255.0f;
        }
    }

    fclose(f);
    return x;
}

/* Loads an MNIST IDX label file. Each label is one byte, the digit 0-9.
 * Returns a malloc'd array (the caller must free() it) and writes the number
 * of labels into *count_out. On any error: prints why and returns NULL,
 * leaving *count_out untouched. */
uint8_t *mnist_load_labels(const char *path, size_t *count_out) {
    /* "rb": binary mode, or Windows corrupts the bytes. */
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "Can't open %s. Did you download MNIST into data/?\n", path);
        return NULL;
    }

    /* Label header is only two big-endian uint32s: magic and count (no rows/cols). */
    uint32_t magic, count;
    if (!read_be_u32(f, &magic) || !read_be_u32(f, &count)) {
        fprintf(stderr, "%s: file too short to have a header\n", path);
        fclose(f);
        return NULL;
    }

    /* 2049 identifies a label file (images use 2051). */
    if (magic != 2049) {
        fprintf(stderr, "%s: magic number is %u, expected 2049 (is this an image file?)\n",
                path, (unsigned)magic);
        fclose(f);
        return NULL;
    }

    /* One byte per label. Note: malloc(0) may return NULL, so a count of 0
     * would be reported as out of memory. MNIST never has 0 labels. */
    uint8_t *labels = malloc(count);
    if (labels == NULL) {
        fprintf(stderr, "%s: out of memory allocating %u labels\n", path, (unsigned)count);
        fclose(f);
        return NULL;
    }

    /* Labels total only ~60 KB, so read them all in one fread, unlike the images. */
    if (fread(labels, 1, count, f) != count) {
        fprintf(stderr, "%s: file ended before all labels were read\n", path);
        free(labels);   /* we malloc'd it, so we free it before bailing out */
        fclose(f);
        return NULL;
    }

    fclose(f);
    /* Set the count only on success, so the caller never gets a count without an array. */
    *count_out = count;
    return labels;
}