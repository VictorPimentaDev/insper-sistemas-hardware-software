#include "arrays.h"

#include <stdio.h>

int main(void) {
    int v[] = {4, 7, 15, -3, 9};
    printf("arr_soma = %d\n", arr_soma(v, 5));
    printf("arr_soma_menor_terceiro({4,7,15}) = %d\n", arr_soma_menor_terceiro(v));
    printf("arr_first_neg = %d\n", arr_first_neg(v, 5));

    unsigned short u[3] = {0};
    rev_preenche_u16(u);
    printf("rev_preenche_u16 = [%hu, %hu, %hu]\n", u[0], u[1], u[2]);
    printf("rev_soma_multiplos4(5) = %d\n", rev_soma_multiplos4(5));
    return 0;
}
