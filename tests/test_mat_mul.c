#include "matrix.h"
#include <stdio.h>

/* Every value used here is a small integer, which float represents exactly,
 * so results can be compared with == instead of a tolerance. */

static Matrix from_values(size_t rows, size_t cols, const float *values) {
    Matrix m = mat_create(rows, cols);
    for (size_t i = 0; i < rows; i++)
        for (size_t j = 0; j < cols; j++)
            mat_set(&m, i, j, values[i * cols + j]);
    return m;
}

/* Multiplies a (n x m) by b (m x p), compares with expected (n x p).
 * Returns the number of failures. */
static int check_mul(const char *name, size_t n, size_t m, size_t p,
                     const float *a_vals, const float *b_vals,
                     const float *expected) {
    int failures = 0;
    Matrix a = from_values(n, m, a_vals);
    Matrix b = from_values(m, p, b_vals);
    Matrix c = mat_mul(&a, &b);

    if (c.rows != n || c.cols != p) {
        fprintf(stderr, "%s: got shape (%zu, %zu), expected (%zu, %zu)\n",
                name, c.rows, c.cols, n, p);
        failures++;
    } else {
        for (size_t i = 0; i < n; i++) {
            for (size_t j = 0; j < p; j++) {
                float got = mat_get(&c, i, j);
                float want = expected[i * p + j];
                if (got != want) {
                    fprintf(stderr, "%s: (%zu, %zu) got %g, expected %g\n",
                            name, i, j, got, want);
                    failures++;
                }
            }
        }
    }

    mat_free(&a);
    mat_free(&b);
    mat_free(&c);
    return failures;
}

int main(void) {
    int failures = 0;
    const float m23[] = {1, 2, 3,
                         4, 5, 6};
    const float m32[] = {7, 8,
                         9, 10,
                         11, 12};

    /* Non-square, so mixed-up rows/cols can't pass by accident. */
    failures += check_mul("2x3 * 3x2", 2, 3, 2, m23, m32,
                          (const float[]){58, 64,
                                          139, 154});

    failures += check_mul("identity", 2, 2, 2,
                          (const float[]){1, 0, 0, 1},
                          (const float[]){-3, 4, 5, -6},
                          (const float[]){-3, 4, 5, -6});

    /* Row vector * matrix: one input through a layer (x * W). */
    failures += check_mul("1x3 * 3x2", 1, 3, 2,
                          (const float[]){1, -2, 3}, m32,
                          (const float[]){22, 24});

    /* Matrix * column vector. */
    failures += check_mul("2x3 * 3x1", 2, 3, 1, m23,
                          (const float[]){1, -2, 3},
                          (const float[]){6, 12});

    return failures ? 1 : 0;
}
