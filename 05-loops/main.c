#include "loops.h"

#include <inttypes.h>
#include <stdio.h>

int main(void) {
    printf("soma_2n(10) = %d\n", soma_2n(10));
    printf("funcao_slide(10, 20) = %d\n", funcao_slide(10, 20));
    printf("soma_faixa(1, 100) = %ld\n", soma_faixa(1, 100));
    printf("fatorial_iter(12) = %" PRIu64 "\n", fatorial_iter(12));
    printf("mdc_euclides(48, 18) = %u\n", mdc_euclides(48, 18));
    return 0;
}
