#include "test_util.h"
#include <stdint.h>

/* mat_get / mat_set on a 3x4 matrix.
 *
 * Partitions:  index inside [0, size)  -> reads/writes that element
 *              index >= size           -> abort
 * Boundaries:  0, 1, size-2, size-1 | size, size+1, SIZE_MAX
 *              (size_t has no negatives: -1 arrives as SIZE_MAX)
 * Rows and columns are varied one at a time, so each check is tested alone. */

enum { ROWS = 3, COLS = 4 };

int main(void) {
    volatile int failures = 0;  /* volatile: see EXPECT_ABORT */
    Matrix m = mat_create(ROWS, COLS);
    float expected[ROWS * COLS] = {0};

    /* Valid: covers every index, so all the valid boundaries are included.
     * Checking the raw array each time shows that set writes to
     * data[i*cols + j] and to nothing else. */
    for (size_t i = 0; i < ROWS; i++) {
        for (size_t j = 0; j < COLS; j++) {
            float value = (float)(i * COLS + j + 1);
            mat_set(&m, i, j, value);
            expected[i * COLS + j] = value;

            if (mat_get(&m, i, j) != value) {
                fprintf(stderr, "get: (%zu, %zu) got %g, expected %g\n",
                        i, j, mat_get(&m, i, j), value);
                failures++;
            }
            for (size_t k = 0; k < ROWS * COLS; k++) {
                if (m.data[k] != expected[k]) {
                    fprintf(stderr, "set (%zu, %zu): data[%zu] is %g, expected %g\n",
                            i, j, k, m.data[k], expected[k]);
                    failures++;
                }
            }
        }
    }

    /* Invalid row, valid column. */
    EXPECT_ABORT("get i=rows", mat_get(&m, ROWS, 0));
    EXPECT_ABORT("get i=rows+1", mat_get(&m, ROWS + 1, 0));
    EXPECT_ABORT("get i=SIZE_MAX", mat_get(&m, SIZE_MAX, 0));
    EXPECT_ABORT("set i=rows", mat_set(&m, ROWS, 0, 99.0f));
    EXPECT_ABORT("set i=rows+1", mat_set(&m, ROWS + 1, 0, 99.0f));
    EXPECT_ABORT("set i=SIZE_MAX", mat_set(&m, SIZE_MAX, 0, 99.0f));

    /* Valid row, invalid column. (0, cols) is still inside the array (it is
     * element (1, 0)), so only the explicit check can catch it, not ASan. */
    EXPECT_ABORT("get j=cols", mat_get(&m, 0, COLS));
    EXPECT_ABORT("get j=cols+1", mat_get(&m, 0, COLS + 1));
    EXPECT_ABORT("get j=SIZE_MAX", mat_get(&m, 1, SIZE_MAX));
    EXPECT_ABORT("set j=cols", mat_set(&m, 0, COLS, 99.0f));
    EXPECT_ABORT("set j=cols+1", mat_set(&m, 0, COLS + 1, 99.0f));
    EXPECT_ABORT("set j=SIZE_MAX", mat_set(&m, 1, SIZE_MAX, 99.0f));

    /* Both invalid. */
    EXPECT_ABORT("get both", mat_get(&m, ROWS, COLS));
    EXPECT_ABORT("set both", mat_set(&m, ROWS, COLS, 99.0f));

    /* None of the rejected writes changed anything. */
    failures += check_matrix("after rejected sets", &m, ROWS, COLS, expected);
    mat_free(&m);

    /* Smallest matrix: index 0 is both the first and last valid index. */
    Matrix one = mat_create(1, 1);
    mat_set(&one, 0, 0, 5.0f);
    failures += check_matrix("1x1", &one, 1, 1, (const float[]){5});
    EXPECT_ABORT("1x1 get (1, 0)", mat_get(&one, 1, 0));
    EXPECT_ABORT("1x1 get (0, 1)", mat_get(&one, 0, 1));
    mat_free(&one);

    /* Empty matrix: no index is valid, not even (0, 0). */
    Matrix empty = mat_create(0, 0);
    EXPECT_ABORT("0x0 get (0, 0)", mat_get(&empty, 0, 0));
    EXPECT_ABORT("0x0 set (0, 0)", mat_set(&empty, 0, 0, 1.0f));
    mat_free(&empty);

    return failures ? 1 : 0;
}
