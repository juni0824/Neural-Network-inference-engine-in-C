#include "matrix.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Fills m and returns how many elements fall outside [lo, hi). */
static int count_outside(Matrix *m, float lo, float hi) {
    int outside = 0;
    mat_fill_random(m, lo, hi);
    for (size_t i = 0; i < m->rows; i++) {
        for (size_t j = 0; j < m->cols; j++) {
            float v = mat_get(m, i, j);
            if (!(v >= lo && v < hi))
                outside++;
        }
    }
    return outside;
}

int main(void) {
    int failures = 0;
    Matrix a = mat_create(50, 40);
    Matrix b = mat_create(50, 40);

    srand(1);
    int outside = count_outside(&a, -1.0f, 1.0f);
    if (outside) {
        fprintf(stderr, "fill_random: %d values outside [-1, 1)\n", outside);
        failures++;
    }

    /* hi is the very next float after lo, so lo is the only valid result.
     * Without the guard against rounding up, about half of these equal hi. */
    outside = count_outside(&b, 1.0f, nextafterf(1.0f, 2.0f));
    if (outside) {
        fprintf(stderr, "fill_random: %d values rounded up to hi\n", outside);
        failures++;
    }

    /* Same seed, same values; and the values actually vary. */
    srand(1);
    mat_fill_random(&b, -1.0f, 1.0f);
    int varies = 0;
    for (size_t i = 0; i < a.rows; i++) {
        for (size_t j = 0; j < a.cols; j++) {
            if (mat_get(&a, i, j) != mat_get(&b, i, j)) {
                fprintf(stderr, "fill_random: same seed differs at (%zu, %zu)\n", i, j);
                failures++;
            }
            if (mat_get(&a, i, j) != mat_get(&a, 0, 0))
                varies = 1;
        }
    }
    if (!varies) {
        fprintf(stderr, "fill_random: every value is identical\n");
        failures++;
    }

    mat_free(&a);
    mat_free(&b);
    return failures ? 1 : 0;
}
