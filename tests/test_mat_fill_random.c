#include "matrix.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* mat_fill_random, values in [lo, hi).
 *
 * Partitions:  range below zero, across zero, above zero
 * Boundaries:  lo = 0, hi = 0;  narrowest range (one float) and widest range;
 *              dimension 0 | 1
 * Not tested: lo >= hi, because matrix.h doesn't say what should happen. */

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

    /* One range per partition, plus ranges that start or end at 0. Besides
     * staying inside, 2000 values should reach the outer tenth at each end. */
    const struct { float lo, hi; } ranges[] = {
        {-3.0f, -1.0f}, {-2.0f, 0.0f}, {-1.0f, 1.0f}, {0.0f, 2.0f}, {1.0f, 3.0f},
        {-FLT_MAX, FLT_MAX},
    };
    for (size_t r = 0; r < sizeof ranges / sizeof ranges[0]; r++) {
        const float lo = ranges[r].lo, hi = ranges[r].hi;
        outside = count_outside(&a, lo, hi);
        if (outside) {
            fprintf(stderr, "fill_random: %d values outside [%g, %g)\n", outside, lo, hi);
            failures++;
        }
        float min = mat_get(&a, 0, 0), max = min;
        for (size_t i = 0; i < a.rows; i++) {
            for (size_t j = 0; j < a.cols; j++) {
                min = fminf(min, mat_get(&a, i, j));
                max = fmaxf(max, mat_get(&a, i, j));
            }
        }
        /* double, because hi - lo overflows float for the widest range. */
        const double tenth = ((double)hi - lo) / 10;
        if (min > lo + tenth || max < hi - tenth) {
            fprintf(stderr, "fill_random: [%g, %g) only produced %g to %g\n",
                    lo, hi, min, max);
            failures++;
        }
    }

    mat_free(&a);
    mat_free(&b);

    /* Smallest shapes. The empty ones must simply not crash. */
    const size_t shapes[][2] = {{1, 1}, {0, 0}, {0, 3}, {3, 0}};
    for (size_t k = 0; k < sizeof shapes / sizeof shapes[0]; k++) {
        Matrix m = mat_create(shapes[k][0], shapes[k][1]);
        if (count_outside(&m, 1.0f, 2.0f)) {
            fprintf(stderr, "fill_random: %zux%zu outside [1, 2)\n", m.rows, m.cols);
            failures++;
        }
        mat_free(&m);
    }

    return failures ? 1 : 0;
}
