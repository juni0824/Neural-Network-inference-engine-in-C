#ifndef TEST_UTIL_H
#define TEST_UTIL_H

#include "matrix.h"
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>

/* Builds a matrix from row-major values. The caller must mat_free() it. */
static inline Matrix make_matrix(size_t rows, size_t cols, const float *values) {
    Matrix m = mat_create(rows, cols);
    for (size_t i = 0; i < rows; i++)
        for (size_t j = 0; j < cols; j++)
            mat_set(&m, i, j, values[i * cols + j]);
    return m;
}

/* Compares shape and every element exactly. Returns the number of failures.
 * expected may be NULL when the shape has no elements. */
static inline int check_matrix(const char *name, const Matrix *m,
                               size_t rows, size_t cols, const float *expected) {
    int bad = 0;
    if (m->rows != rows || m->cols != cols) {
        fprintf(stderr, "%s: got shape (%zu, %zu), expected (%zu, %zu)\n",
                name, m->rows, m->cols, rows, cols);
        return 1;
    }
    for (size_t i = 0; i < rows; i++) {
        for (size_t j = 0; j < cols; j++) {
            float got = mat_get(m, i, j);
            float want = expected[i * cols + j];
            if (got != want) {
                fprintf(stderr, "%s: (%zu, %zu) got %g, expected %g\n",
                        name, i, j, got, want);
                bad++;
            }
        }
    }
    return bad;
}

static jmp_buf abort_jmp;

static inline void on_abort(int sig) {
    (void)sig;
    longjmp(abort_jmp, 1);
}

/* Runs stmt and adds 1 to the caller's `failures` if it does NOT abort().
 * C11 lets a program survive abort() if its SIGABRT handler never returns, so
 * the handler jumps back here. This avoids fork(), which Windows lacks.
 * Declare `failures` volatile: longjmp may otherwise lose changes to locals.
 * The function under test still prints its own error message to stderr. */
#define EXPECT_ABORT(name, stmt)                                     \
    do {                                                             \
        signal(SIGABRT, on_abort);                                   \
        if (setjmp(abort_jmp) == 0) {                                \
            stmt;                                                    \
            fprintf(stderr, "%s: expected abort(), but it returned\n", name); \
            failures++;                                              \
        }                                                            \
        signal(SIGABRT, SIG_DFL);                                    \
    } while (0)

#endif
