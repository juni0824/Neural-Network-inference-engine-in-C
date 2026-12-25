#include "matrix.h"
#include <stdio.h>

int main(void) {
    int failures = 0;
    Matrix m = mat_create(2, 3);
    for (size_t i = 0; i < 2; i++)
        for (size_t j = 0; j < 3; j++)
            mat_set(&m, i, j, (float)(i * 3 + j + 1));

    /* -0.5 is a power of two, so the products are exact. */
    mat_scale(&m, -0.5f);

    for (size_t i = 0; i < 2; i++) {
        for (size_t j = 0; j < 3; j++) {
            float want = (float)(i * 3 + j + 1) * -0.5f;
            float got = mat_get(&m, i, j);
            if (got != want) {
                fprintf(stderr, "scale: (%zu, %zu) got %g, expected %g\n", i, j, got, want);
                failures++;
            }
        }
    }

    mat_free(&m);
    return failures ? 1 : 0;
}
