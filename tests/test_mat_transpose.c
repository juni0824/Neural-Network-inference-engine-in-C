#include "test_util.h"

/* mat_transpose. Every shape is valid, so there is no abort partition.
 *
 * Partitions:  wide, tall, square, row vector, column vector, empty
 * Boundaries:  dimension 0 | 1 | 2 */

static int check_transpose(const char *name, size_t rows, size_t cols,
                           const float *values, const float *expected) {
    int bad = 0;
    Matrix a = make_matrix(rows, cols, values);
    Matrix t = mat_transpose(&a);
    Matrix back = mat_transpose(&t);

    bad += check_matrix(name, &t, cols, rows, expected);
    /* Transposing twice gives the original, and the input is untouched. */
    bad += check_matrix(name, &back, rows, cols, values);
    bad += check_matrix(name, &a, rows, cols, values);

    mat_free(&a);
    mat_free(&t);
    mat_free(&back);
    return bad;
}

int main(void) {
    int failures = 0;
    const float seq[] = {1, 2, 3, 4, 5, 6};

    failures += check_transpose("wide 2x3", 2, 3, seq,
                                (const float[]){1, 4,
                                                2, 5,
                                                3, 6});
    failures += check_transpose("tall 3x2", 3, 2, seq,
                                (const float[]){1, 3, 5,
                                                2, 4, 6});
    failures += check_transpose("square 2x2", 2, 2, seq,
                                (const float[]){1, 3,
                                                2, 4});
    failures += check_transpose("row 1x3", 1, 3, seq, seq);
    failures += check_transpose("column 3x1", 3, 1, seq, seq);
    failures += check_transpose("1x1", 1, 1, seq, seq);

    failures += check_transpose("empty 0x0", 0, 0, NULL, NULL);
    failures += check_transpose("empty 0x3", 0, 3, NULL, NULL);
    failures += check_transpose("empty 3x0", 3, 0, NULL, NULL);

    return failures ? 1 : 0;
}
