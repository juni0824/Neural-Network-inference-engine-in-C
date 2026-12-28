#include "test_util.h"
#include <stdint.h>

/* mat_create / mat_free.
 *
 * Partitions:  no elements (a dimension is 0) -> valid, has a shape only
 *              normal size                    -> valid, zero-filled
 *              too big to allocate            -> abort
 *              rows * cols overflows size_t   -> abort
 * Boundaries:  dimension 0 | 1 | 2;  element count either side of the point
 *              where the byte count, then the element count, overflows. */

/* By default ASan kills the program on a huge calloc. This makes it return
 * NULL like the normal allocator. Unused in non-ASan builds. */
const char *__asan_default_options(void);
const char *__asan_default_options(void) {
    return "allocator_may_return_null=1";
}

static int check_freed(const char *name, const Matrix *m) {
    if (m->data != NULL || m->rows != 0 || m->cols != 0) {
        fprintf(stderr, "%s: free did not reset data, rows and cols\n", name);
        return 1;
    }
    return 0;
}

static int check_create(size_t rows, size_t cols) {
    int bad = 0;
    char name[64];
    snprintf(name, sizeof name, "create %zux%zu", rows, cols);

    /* Leave non-zero values in freed memory first, so that a missing
     * zero-fill is likely to show up. */
    Matrix dirty = mat_create(rows, cols);
    for (size_t k = 0; k < rows * cols; k++)
        dirty.data[k] = 7.0f;
    mat_free(&dirty);

    Matrix m = mat_create(rows, cols);
    if (m.rows != rows || m.cols != cols) {
        fprintf(stderr, "%s: got shape (%zu, %zu)\n", name, m.rows, m.cols);
        bad++;
    }
    for (size_t k = 0; k < rows * cols; k++) {
        if (m.data[k] != 0.0f) {
            fprintf(stderr, "%s: data[%zu] is %g, expected 0\n", name, k, m.data[k]);
            bad++;
        }
    }
    mat_free(&m);
    bad += check_freed(name, &m);

    /* Freeing an already freed matrix is harmless. */
    mat_free(&m);
    bad += check_freed(name, &m);
    return bad;
}

/* Frees the result so a wrongly accepted size isn't also reported as a leak. */
static void create_and_free(size_t rows, size_t cols) {
    Matrix m = mat_create(rows, cols);
    mat_free(&m);
}

int main(void) {
    volatile int failures = 0;  /* volatile: see EXPECT_ABORT */

    /* No elements. */
    failures += check_create(0, 0);
    failures += check_create(0, 3);
    failures += check_create(3, 0);

    /* Normal sizes, from the smallest up. */
    failures += check_create(1, 1);
    failures += check_create(1, 2);
    failures += check_create(2, 1);
    failures += check_create(2, 3);
    failures += check_create(64, 100);

    /* Byte count is the largest that fits in size_t, then just overflows. */
    const size_t max_floats = SIZE_MAX / sizeof(float);
    EXPECT_ABORT("create max_floats x 1", create_and_free(max_floats, 1));
    EXPECT_ABORT("create max_floats+1 x 1", create_and_free(max_floats + 1, 1));

    /* Element count: the largest that fits, then rows * cols wrapping to
     * exactly 0, then wrapping to 2 (a small size that looks valid). */
    const size_t half = SIZE_MAX / 2 + 1;
    EXPECT_ABORT("create SIZE_MAX x 1", create_and_free(SIZE_MAX, 1));
    EXPECT_ABORT("create, rows*cols wraps to 0", create_and_free(half, 2));
    EXPECT_ABORT("create, rows*cols wraps to 2", create_and_free(half + 1, 2));

    return failures ? 1 : 0;
}
