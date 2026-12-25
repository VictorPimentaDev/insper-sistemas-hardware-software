#include "threads.h"

#include <stdio.h>

int main(void) {
    int a[] = {2, 3, 4, 5};
    int b[] = {10, 10, 10, 10};
    long produtos[4];
    multiplica_em_threads(a, b, 4, produtos);
    printf("4 threads multiplicando (a, b):");
    for (int i = 0; i < 4; i++) {
        printf(" (%d,%d)=%ld", a[i], b[i], produtos[i]);
    }
    printf("\n");

    int ids[8];
    threads_com_indices(8, ids);
    printf("indices vistos pelas 8 threads (cada um no heap):");
    for (int i = 0; i < 8; i++) {
        printf(" %d", ids[i]);
    }
    printf("\n");

    printf("soma_indices_threads(100) = %ld\n", soma_indices_threads(100));
    return 0;
}
