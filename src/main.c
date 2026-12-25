#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    /* Fixed seed on purpose: the same random weights on every run makes
     * experiments reproducible. Change it to get different weights. */
    srand(42);

    printf("nn: ok\n");
    return 0;
}
