#include <stdio.h>
#include <stdlib.h>
#include "mnist.h"

int main(void)
{
    /* Fixed seed on purpose: the same random weights on every run makes
     * experiments reproducible. Change it to get different weights. */
    srand(42);

    Matrix x = mnist_load_images("data/train-images-idx3-ubyte");
    if(x.data == NULL){
        return 1;
    }

    printf("loaded %zu images of %zu pixels\n", x.rows, x.cols);

    size_t n;
    uint8_t *labels = mnist_load_labels("data/train-labels-idx1-ubyte", &n);
    if(labels == NULL){
        mat_free(&x);
        return 1;
    }

    printf("loaded %zu labels\n", n);
    printf("label of image 0: %u\n", (unsigned)labels[0]);

    for(int r = 0; r < 28; ++r){
        for(int c = 0; c < 28; ++c){
            float p = x.data[0 * 784 + r * 28 + c];
            putchar(p > 0.5f ? '#' : '.');
        }
        putchar('\n');
    }

    free(labels);
    mat_free(&x);
    return 0;
}
