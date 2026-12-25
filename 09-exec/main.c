#include "exec.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    /* localiza os binarios auxiliares na mesma pasta deste executavel */
    const char *barra = strrchr(argv[0], '/');
    char dir[512] = ".";
    if (barra != NULL) {
        snprintf(dir, sizeof(dir), "%.*s", (int)(barra - argv[0]), argv[0]);
    }
    char eh_par_bin[600], siscoin_bin[600], estado[600];
    snprintf(eh_par_bin, sizeof(eh_par_bin), "%s/eh_par", dir);
    snprintf(siscoin_bin, sizeof(siscoin_bin), "%s/siscoin_sim", dir);
    snprintf(estado, sizeof(estado), "/tmp/siscoin_estado_%d.txt", (int)getpid());

    printf("argc deste programa = %d, argv[0] = %s\n", argc, argv[0]);

    char *args_soma[] = {"soma", "10", "2.5", "abc", "7", NULL};
    double s = 0.0;
    soma_argumentos(5, args_soma, &s);
    printf("soma 10 2.5 abc 7 = %g (abc conta como 0)\n", s);

    long numeros[] = {10, 7, 0, 42, -3, 8};
    int resultados[6];
    int qtd = classifica_pares(eh_par_bin, numeros, 6, resultados);
    printf("classifica_pares via fork+exec de eh_par:");
    for (int i = 0; i < qtd; i++) {
        printf(" %ld->%s", numeros[i], resultados[i] == 1 ? "par" : "impar");
    }
    printf(" | parou em %ld (eh_par retornou -1)\n", numeros[qtd]);

    char *args_sis[] = {"siscoin_sim", "abc123", "def456", "25.1", estado, NULL};
    int tentativas = 0, ultimo = 0;
    int r = repete_ate_sucesso(siscoin_bin, args_sis, 20, &tentativas, &ultimo);
    printf("SisCoin abc123 -> def456: resultado %d apos %d tentativas\n", r, tentativas);
    unlink(estado);

    char *args_neg[] = {"siscoin_sim", "abc123", "def456", "-4", estado, NULL};
    r = repete_ate_sucesso(siscoin_bin, args_neg, 20, &tentativas, &ultimo);
    printf("SisCoin com valor -4: resultado %d apos %d tentativa(s)\n", r, tentativas);
    unlink(estado);
    return 0;
}
