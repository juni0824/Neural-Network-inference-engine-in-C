#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>

/* Row-major: element (i, j) lives at data[i * cols + j]. */
typedef struct {
    size_t rows;
    size_t cols;
    float *data;
} Matrix;

/*
 * Ownership: every function that RETURNS a Matrix allocates it,
 * and the caller must mat_free() it.
 * Shape mismatches are programmer bugs: print the shapes and abort().
 */

Matrix mat_create(size_t rows, size_t cols);   /* zero-filled; aborts if out of memory */
void   mat_free(Matrix *m);                    /* free data, then set data=NULL, rows=cols=0 */

float  mat_get(const Matrix *m, size_t i, size_t j);           /* bounds-checked */
void   mat_set(Matrix *m, size_t i, size_t j, float value);    /* bounds-checked */

Matrix mat_mul(const Matrix *a, const Matrix *b);   /* requires a->cols == b->rows */
Matrix mat_add(const Matrix *a, const Matrix *b);   /* requires same shape */
Matrix mat_transpose(const Matrix *a);

void   mat_scale(Matrix *m, float s);                  /* in place */
void   mat_fill_random(Matrix *m, float lo, float hi); /* in place, values in [lo, hi); seed with srand() */
void   mat_print(const Matrix *m);                     /* for debugging */

#endif