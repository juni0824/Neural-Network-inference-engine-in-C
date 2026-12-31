#ifndef MNIST_H
#define MNIST_H
#include "matrix.h"
#include <stdint.h>

/* Opens an MNIST file and prints its header. Returns 0 on success, -1 on error. */
int mnist_print_header(const char *path);
Matrix mnist_load_images(const char *path);
uint8_t *mnist_load_labels(const char *path, size_t *count);
#endif