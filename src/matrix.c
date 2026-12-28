#include "matrix.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>


// Creates a new matrix with the specified number of rows and columns, initialized to zero.
Matrix mat_create(size_t rows, size_t cols) {
    if (cols != 0 && rows > SIZE_MAX / cols) {
        fprintf(stderr, "Matrix shape (%zu, %zu) is too large\n", rows, cols);
        abort();
    }
    Matrix m;
    m.rows = rows;
    m.cols = cols;
    m.data = (float *)calloc(rows * cols, sizeof(float));
    // calloc may legally return NULL for a zero-size request; that isn't a failure.
    if (m.data == NULL && rows != 0 && cols != 0) {
        fprintf(stderr, "Out of memory allocating matrix of shape (%zu, %zu)\n", rows, cols);
        abort();
    }
    return m;
}

// Frees the memory allocated for the matrix and resets its fields.
void mat_free(Matrix *m) {
    if (m->data) {
        free(m->data);
        m->data = NULL;
    }
    m->rows = 0;
    m->cols = 0;
}

// Retrieves the value at the specified row and column, with bounds checking.
float mat_get(const Matrix *m, size_t i, size_t j) {
    if (i >= m->rows || j >= m->cols) {
        fprintf(stderr, "Index out of bounds: (%zu, %zu) for matrix of shape (%zu, %zu)\n", i, j, m->rows, m->cols);
        abort();
    }
    return m->data[i * m->cols + j];
}

// Sets the value at the specified row and column, with bounds checking.
void mat_set(Matrix *m, size_t i, size_t j, float value) {
    if (i >= m->rows || j >= m->cols) {
        fprintf(stderr, "Index out of bounds: (%zu, %zu) for matrix of shape (%zu, %zu)\n", i, j, m->rows, m->cols);
        abort();
    }
    m->data[i * m->cols + j] = value;
}

// Multiplies two matrices and returns the result. 
// Requires that the number of columns in the first matrix equals the number of rows in the second matrix.
Matrix mat_mul(const Matrix *a, const Matrix *b) {
    if (a->cols != b->rows) {
        fprintf(stderr, "Incompatible matrix dimensions: (%zu, %zu) and (%zu, %zu)\n", a->rows, a->cols, b->rows, b->cols);
        abort();
    }

    Matrix c = mat_create(a->rows, b->cols);
    // i-k-j order: b and c are both walked left to right along their rows, so
    // memory access is sequential. Accumulating into c relies on mat_create
    // zero-filling it. Raw pointers are safe here: shapes were checked above.
    for (size_t i = 0; i < a->rows; i++) {
        float *c_row = &c.data[i * c.cols];
        for (size_t k = 0; k < a->cols; k++) {
            const float a_ik = a->data[i * a->cols + k];
            const float *b_row = &b->data[k * b->cols];
            for (size_t j = 0; j < b->cols; j++) {
                c_row[j] += a_ik * b_row[j];
            }
        }
    }
    return c;
}

// Adds two matrices and returns the result. Requires that both matrices have the same shape.
Matrix mat_add(const Matrix *a, const Matrix *b) {
    if (a->rows != b->rows || a->cols != b->cols) {
        fprintf(stderr, "Incompatible matrix dimensions for addition: (%zu, %zu) and (%zu, %zu)\n", a->rows, a->cols, b->rows, b->cols);
        abort();
    }

    Matrix c = mat_create(a->rows, a->cols);
    const size_t n = c.rows * c.cols;
    for (size_t i = 0; i < n; i++) {
        c.data[i] = a->data[i] + b->data[i];
    }
    return c;
}

// transposes the given matrix and returns the result.
Matrix mat_transpose(const Matrix *a) {
    Matrix t = mat_create(a->cols, a->rows);
    for (size_t i = 0; i < a->rows; i++) {
        for (size_t j = 0; j < a->cols; j++) {
            float value = mat_get(a, i, j);
            mat_set(&t, j, i, value);
        }
    }
    return t;
}

// Scales the matrix in place by the given scalar value.
void mat_scale(Matrix *m, float s) {
    const size_t n = m->rows * m->cols;
    for (size_t i = 0; i < n; i++) {
        m->data[i] *= s;
    }
}

// Fills the matrix with random values in the range [lo, hi).
// Uses rand(), so the caller controls reproducibility by calling srand().
void mat_fill_random(Matrix *m, float lo, float hi) {
    const size_t n = m->rows * m->cols;
    const double range = (double)hi - lo;
    for (size_t i = 0; i < n; i++) {
        // double, because float can't represent RAND_MAX exactly; + 1.0 keeps u < 1.
        const double u = rand() / (RAND_MAX + 1.0);
        float value = (float)(lo + u * range);
        // Converting to float can still round up to hi, so step back below it.
        if (value >= hi) {
            value = nextafterf(hi, lo);
        }
        m->data[i] = value;
    }
}

// Prints the matrix to the standard output for debugging purposes.
void mat_print(const Matrix *m) {
    for (size_t i = 0; i < m->rows; i++) {
        for (size_t j = 0; j < m->cols; j++) {
            printf("%f ", mat_get(m, i, j));
        }
        printf("\n");
    }
}