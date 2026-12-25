#include "matrix.h"
#include <stdio.h>

int main(void) {
    int failures = 0;
    Matrix a = mat_create(2, 3);
    Matrix b = mat_create(2, 3);

    /* a counts up from 0, b is 10x that, so every sum is distinct and exact. */
    for (size_t i = 0; i < 2; i++) {
        for (size_t j = 0; j < 3; j++) {
            mat_set(&a, i, j, (float)(i * 3 + j));
            mat_set(&b, i, j, (float)(10 * (i * 3 + j)));
        }
    }

    Matrix c = mat_add(&a, &b);
    if (c.rows != 2 || c.cols != 3) {
        fprintf(stderr, "add: got shape (%zu, %zu), expected (2, 3)\n", c.rows, c.cols);
        return 1;
    }
    for (size_t i = 0; i < 2; i++) {
        for (size_t j = 0; j < 3; j++) {
            float want = (float)(11 * (i * 3 + j));
            float got = mat_get(&c, i, j);
            if (got != want) {
                fprintf(stderr, "add: (%zu, %zu) got %g, expected %g\n", i, j, got, want);
                failures++;
            }
        }
    }

    mat_free(&a);
    mat_free(&b);
    mat_free(&c);
    return failures ? 1 : 0;
}
