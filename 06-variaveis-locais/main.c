#include "locais.h"

#include <stdio.h>

int main(void) {
    int a = 0, b = 0;
    locais_func1(&a, &b);
    printf("locais_func1 -> a=%d, b=%d\n", a, b);
    printf("classifica_sinal(-5)=%s | classifica_sinal(0)=%s\n",
           classifica_sinal(-5), classifica_sinal(0));

    int x = 30, y = 10, z = 20;
    ordena3(&x, &y, &z);
    printf("ordena3(30,10,20) -> (%d, %d, %d)\n", x, y, z);
    return 0;
}
