#include <stdio.h>
#include <stdlib.h>
#include "mnist.h"

int main(void)
{
    /* Fixed seed on purpose: the same random weights on every run makes
     * experiments reproducible. Change it to get different weights. */
    srand(42);

    if(mnist_print_header("data/train-images-idx3-ubyte") != 0){
        return 1;
    }

    return 0;
}
