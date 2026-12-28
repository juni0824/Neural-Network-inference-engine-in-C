#include "test_util.h"
#include <float.h>
#include <math.h>

/* mat_scale. Every shape and scalar is valid, so there is no abort partition.
 *
 * Partitions:  s < -1, -1 < s < 0, 0 < s < 1, s > 1
 * Boundaries:  s = -1, 0, 1;  dimension 0 | 1;  results at and past FLT_MAX */

static int check_scale(const char *name, size_t rows, size_t cols, float s,
                       const float *values, const float *expected) {
    Matrix m = make_matrix(rows, cols, values);
    mat_scale(&m, s);
    int bad = check_matrix(name, &m, rows, cols, expected);
    mat_free(&m);
    return bad;
}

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

    /* -1 < s < 0 is covered above; these are the other scalars. */
    const float v[] = {-2, 0, 4};
    failures += check_scale("scale -2", 1, 3, -2.0f, v, (const float[]){4, 0, -8});
    failures += check_scale("scale -1", 1, 3, -1.0f, v, (const float[]){2, 0, -4});
    failures += check_scale("scale 0", 1, 3, 0.0f, v, (const float[]){0, 0, 0});
    failures += check_scale("scale 0.5", 1, 3, 0.5f, v, (const float[]){-1, 0, 2});
    failures += check_scale("scale 1", 1, 3, 1.0f, v, v);
    failures += check_scale("scale 3", 1, 3, 3.0f, v, (const float[]){-6, 0, 12});

    /* Exactly the largest float, then past it: IEEE floats overflow to inf. */
    failures += check_scale("scale to FLT_MAX", 1, 1, 2.0f,
                            (const float[]){FLT_MAX / 2}, (const float[]){FLT_MAX});
    failures += check_scale("scale past FLT_MAX", 1, 1, 2.0f,
                            (const float[]){FLT_MAX}, (const float[]){INFINITY});

    /* Shapes with no elements. */
    failures += check_scale("scale 0x0", 0, 0, 2.0f, NULL, NULL);
    failures += check_scale("scale 0x3", 0, 3, 2.0f, NULL, NULL);
    failures += check_scale("scale 3x0", 3, 0, 2.0f, NULL, NULL);

    return failures ? 1 : 0;
}
