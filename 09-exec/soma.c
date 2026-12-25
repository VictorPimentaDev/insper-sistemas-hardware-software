#include "exec.h"

#include <stdio.h>

/* Aula 12: soma os argumentos da linha de comando. */
int main(int argc, char *argv[]) {
    double soma = 0.0;
    if (!soma_argumentos(argc, argv, &soma)) {
        fprintf(stderr, "erro: informe pelo menos 2 argumentos\n");
        return 1;
    }
    printf("soma = %g\n", soma);
    return 0;
}
