#include "exec.h"

#include <stdio.h>
#include <stdlib.h>

/* Programa auxiliar da Aula 12. Uso: eh_par <inteiro>
 * Retorna 1 (par), 0 (impar) ou -1 (negativo / uso incorreto). */
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "uso: %s <inteiro>\n", argv[0]);
        return -1;
    }
    return eh_par(atol(argv[1]));
}
