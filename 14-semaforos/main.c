#include "semaforos.h"

#include <stdio.h>

int main(void) {
    char log5[5];
    rendezvous(log5);
    printf("rendez-vous (A,B antes de C,D): ordem = %s\n", log5);

    int antes[4], depois[4];
    barreira_n_threads(4, antes, depois);
    printf("barreira com 4 threads: posicoes 'antes' =");
    for (int i = 0; i < 4; i++) printf(" %d", antes[i]);
    printf(" | posicoes 'depois' =");
    for (int i = 0; i < 4; i++) printf(" %d", depois[i]);
    printf("\n");

    int pico = 0;
    limite_concorrencia(10, 2, &pico);
    printf("10 threads, maximo 2 simultaneas: pico observado = %d\n", pico);

    long soma = 0;
    int pico_buf = 0;
    int consumidos = produtor_consumidor(3, 2, 5, 1000, &soma, &pico_buf);
    printf("produtor-consumidor (3 produtores, 2 consumidores, buffer 5, 1000 itens): consumidos = %d, soma = %ld (esperado 500500), pico do buffer = %d\n",
           consumidos, soma, pico_buf);

    char log9[9];
    revisao_sincronizacao(log9);
    printf("revisao Aula 20 parte 2: ordem = %s\n", log9);

    char log6[6];
    simulado_q1(log6);
    printf("simulado AF questao 1: ordem = %s\n", log6);

    char *palavras[] = {"mentirasa", "audiofone", "pulso", "mysql", "ferias", "banana",
                        "feliz", "chato", "parangaricutirimirruaro", "harrypotter", "arespostaeh42"};
    int contagem[3];
    classifica_palavras(palavras, 11, 2, contagem, &pico);
    printf("simulado AF questao 4 (11 palavras, max 2 threads):\nRESULTADO:\n");
    for (int i = 0; i < 3; i++) {
        printf("TOTAL CLASSE %d: %d\n", i, contagem[i]);
    }
    printf("pico de threads classificando ao mesmo tempo = %d\n", pico);
    return 0;
}
