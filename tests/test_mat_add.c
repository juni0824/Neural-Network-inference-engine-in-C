#include "test_util.h"

/* mat_add.
 *
 * Partitions:  same shape -> element-wise sum;  different shape -> abort
 * Boundaries:  dimension 0 | 1;  each dimension off by one in both directions */

static int check_add(const char *name, size_t rows, size_t cols,
                     const float *a_vals, const float *b_vals,
                     const float *expected) {
    Matrix a = make_matrix(rows, cols, a_vals);
    Matrix b = make_matrix(rows, cols, b_vals);
    Matrix c = mat_add(&a, &b);
    int bad = check_matrix(name, &c, rows, cols, expected);
    mat_free(&a);
    mat_free(&b);
    mat_free(&c);
    return bad;
}

static void add_shapes(size_t a_rows, size_t a_cols, size_t b_rows, size_t b_cols) {
    Matrix a = mat_create(a_rows, a_cols);
    Matrix b = mat_create(b_rows, b_cols);
    Matrix c = mat_add(&a, &b);
    mat_free(&a);
    mat_free(&b);
    mat_free(&c);
}

int main(void) {
    volatile int failures = 0;  /* volatile: see EXPECT_ABORT */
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

    /* Smallest shapes, and operands of mixed sign that cancel to 0. */
    failures += check_add("add 1x1", 1, 1, (const float[]){2},
                          (const float[]){3}, (const float[]){5});
    failures += check_add("add mixed signs", 1, 3, (const float[]){-1, 2, -3},
                          (const float[]){1, -5, -4}, (const float[]){0, -3, -7});
    failures += check_add("add 0x0", 0, 0, NULL, NULL, NULL);
    failures += check_add("add 0x3", 0, 3, NULL, NULL, NULL);

    /* Mismatches: one dimension at a time, one below and one above. */
    EXPECT_ABORT("add rows-1", add_shapes(2, 3, 1, 3));
    EXPECT_ABORT("add rows+1", add_shapes(2, 3, 3, 3));
    EXPECT_ABORT("add cols-1", add_shapes(2, 3, 2, 2));
    EXPECT_ABORT("add cols+1", add_shapes(2, 3, 2, 4));
    /* Same number of elements, but still a different shape. */
    EXPECT_ABORT("add 2x3 + 3x2", add_shapes(2, 3, 3, 2));
    EXPECT_ABORT("add 0x3 + 3x0", add_shapes(0, 3, 3, 0));

    return failures ? 1 : 0;
}
