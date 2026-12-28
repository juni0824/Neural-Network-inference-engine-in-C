#include "test_util.h"

/* mat_mul, (n x m) * (m x p).
 *
 * Partitions:  a.cols == b.rows -> product;  a.cols != b.rows -> abort
 * Boundaries:  n, m, p at 0 | 1;  b.rows one below and one above a.cols */

/* Every value used here is a small integer, which float represents exactly,
 * so results can be compared with == instead of a tolerance. */

/* Multiplies a (n x m) by b (m x p), compares with expected (n x p).
 * Returns the number of failures. */
static int check_mul(const char *name, size_t n, size_t m, size_t p,
                     const float *a_vals, const float *b_vals,
                     const float *expected) {
    int failures = 0;
    Matrix a = make_matrix(n, m, a_vals);
    Matrix b = make_matrix(m, p, b_vals);
    Matrix c = mat_mul(&a, &b);

    failures += check_matrix(name, &c, n, p, expected);

    mat_free(&a);
    mat_free(&b);
    mat_free(&c);
    return failures;
}

static void mul_shapes(size_t a_rows, size_t a_cols, size_t b_rows, size_t b_cols) {
    Matrix a = mat_create(a_rows, a_cols);
    Matrix b = mat_create(b_rows, b_cols);
    Matrix c = mat_mul(&a, &b);
    mat_free(&a);
    mat_free(&b);
    mat_free(&c);
}

int main(void) {
    volatile int failures = 0;  /* volatile: see EXPECT_ABORT */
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

    /* Every dimension at 1, then only the inner or only the outer ones. */
    failures += check_mul("1x1 * 1x1", 1, 1, 1, (const float[]){-3},
                          (const float[]){4}, (const float[]){-12});
    failures += check_mul("1x3 * 3x1 (dot)", 1, 3, 1, (const float[]){1, 2, 3},
                          (const float[]){4, 5, 6}, (const float[]){32});
    failures += check_mul("2x1 * 1x3 (outer)", 2, 1, 3, (const float[]){2, -1},
                          (const float[]){1, 2, 3},
                          (const float[]){2, 4, 6,
                                          -1, -2, -3});

    /* Each dimension at 0. An empty sum is 0, so m = 0 gives a zero matrix. */
    failures += check_mul("0x3 * 3x2", 0, 3, 2, NULL, m32, NULL);
    failures += check_mul("2x3 * 3x0", 2, 3, 0, m23, NULL, NULL);
    failures += check_mul("2x0 * 0x3", 2, 0, 3, NULL, NULL,
                          (const float[]){0, 0, 0, 0, 0, 0});

    /* Inner dimensions differ by one in each direction. */
    EXPECT_ABORT("mul b.rows = a.cols - 1", mul_shapes(2, 3, 2, 4));
    EXPECT_ABORT("mul b.rows = a.cols + 1", mul_shapes(2, 3, 4, 4));
    /* Same shape, and the outer dimensions match but the inner ones don't. */
    EXPECT_ABORT("mul 2x3 * 2x3", mul_shapes(2, 3, 2, 3));
    EXPECT_ABORT("mul 2x3 * 4x2", mul_shapes(2, 3, 4, 2));
    EXPECT_ABORT("mul 2x0 * 1x2", mul_shapes(2, 0, 1, 2));

    return failures ? 1 : 0;
}
