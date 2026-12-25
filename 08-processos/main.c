#include "processos.h"

#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    printf("pid do processo principal: %d\n", getpid());

    int vp = 0, vf = 0;
    fork_isolamento(5, &vp, &vf);
    printf("exemplo1-fork: variavel no pai = %d, no filho = %d (memorias separadas)\n", vp, vf);

    int ids[9] = {0};
    int processos = cria_n_filhos(8, ids);
    printf("8 filhos: %d processos executaram o corpo\n", processos);
    printf("Eu sou o processo pai, pid=%d, meu id do programa é %d\n", getpid(), ids[0]);
    for (int i = 1; i <= 8; i++) {
        printf("Eu sou um processo filho, meu id do programa é %d\n", ids[i]);
    }

    fim_filho_t fim;
    espera_filho_com_codigo(2, &fim);
    printf("Filho acabou\n");
    printf("Terminou normal?: %d\n", WIFEXITED(fim.wstatus));
    printf("Valor de retorno: %d\n", WEXITSTATUS(fim.wstatus));

    long dobro = 0;
    double metade = 0;
    bool df = false, mf = false;
    dobro_e_metade(21, &dobro, &metade, &df, &mf);
    printf("dobro_e_metade(21): dobro = %ld, metade = %.1f\n", dobro, metade);

    long ops[4];
    quatro_operacoes(20, 4, ops);
    printf("quatro_operacoes(20, 4): sub=%ld soma=%ld div=%ld mul=%ld\n", ops[0], ops[1], ops[2], ops[3]);

    int pais[5];
    int nos = arvore_processos(pais);
    printf("arvore_processos: %d processos; criador de P1..P5 =", nos);
    for (int i = 0; i < 5; i++) {
        printf(" %d", pais[i]);
    }
    printf(" (0 = nenhum)\n");

    int ordens[4], codigos[4];
    int criados = filhos_do_mesmo_pai(4, ordens, codigos);
    printf("filhos_do_mesmo_pai(4): %d filhos, codigos de saida =", criados);
    for (int i = 0; i < criados; i++) {
        printf(" %d", codigos[i]);
    }
    printf("\n");

    int a[] = {3, 9, 1, 7, 2, 8, 4, 6, 5, 0, 10, -1};
    int por_filho[3] = {0};
    int total = conta_menores_paralelo(a, 12, 5, 3, por_filho);
    printf("conta_menores_paralelo(c=5, 3 filhos): parciais = [%d, %d, %d], total = %d\n",
           por_filho[0], por_filho[1], por_filho[2], total);

    int wnohang = -1;
    checa_filho_ainda_rodando(&wnohang);
    printf("waitpid(WNOHANG) com filho vivo retornou %d\n", wnohang);
    return 0;
}
