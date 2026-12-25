#include "sort_merge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Uso: sort_merge <qtd threads> <arquivo com itens> [diretorio de saida]
 * qtd threads deve ser potencia de 2. */
int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("USAGE:\n%s <qtd threads> <arquivo com itens> [dir saida]\n", argv[0]);
        return 1;
    }
    int nthreads = atoi(argv[1]);
    const char *entrada = argv[2];
    const char *dir = argc > 3 ? argv[3] : ".";
    if (nthreads < 1 || (nthreads & (nthreads - 1)) != 0) {
        fprintf(stderr, "erro: qtd threads deve ser potencia de 2\n");
        return 1;
    }
    long n = 0;
    long *v = le_inteiros(entrada, &n);
    if (v == NULL) {
        fprintf(stderr, "erro: nao foi possivel ler %s\n", entrada);
        return 1;
    }
    free(v);

    long *tamanhos = calloc((size_t)nthreads, sizeof(long));
    printf("Serao criadas %d threads para %ld itens.\n", nthreads, n);
    if (fase_sort(entrada, nthreads, dir, tamanhos) != 0) {
        fprintf(stderr, "erro na fase de sort\n");
        free(tamanhos);
        return 1;
    }
    printf("Fase Sort:");
    for (int i = 0; i < nthreads; i++) {
        char caminho[1024];
        snprintf(caminho, sizeof(caminho), "%s/sort_%d.txt", dir, i);
        printf(" sort_%d.txt=%ld%s", i, tamanhos[i], esta_ordenado(caminho, tamanhos[i]) ? "(ordenado)" : "(ERRO)");
    }
    printf("\n");
    free(tamanhos);

    char final[1024];
    if (nthreads == 1) {
        snprintf(final, sizeof(final), "%s/sort_0.txt", dir);
    } else if (fase_merge(nthreads, dir, final, sizeof(final)) != 0) {
        fprintf(stderr, "erro na fase de merge\n");
        return 1;
    }
    printf("Fase Merge: arquivo final %s com %ld itens %s\n", final, n,
           esta_ordenado(final, n) ? "em ordem crescente" : "FORA DE ORDEM");
    return esta_ordenado(final, n) ? 0 : 1;
}
