#include "sinais.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* Simulado AF, questao 3: aproximacao de pi por Monte Carlo que roda para sempre.
 * Ao receber SIGINT mostra o pid, imprime o valor atual de pi, salva em pi.txt
 * (somente open/write/close) e encerra.
 * Uso: pi_sigint [arquivo_saida] [auto]
 * O handler apenas marca uma flag; o trabalho e feito no laco principal, porque
 * printf e snprintf nao sao async-signal-safe. */
static volatile double pi = 0.0;
static volatile sig_atomic_t pediu_saida = 0;

static void handler_sigint(int sinal) {
    (void)sinal;
    pediu_saida = 1;
}

static double random_zero_one(void) {
    return (double)random() / (double)RAND_MAX;
}

int main(int argc, char *argv[]) {
    const char *saida = argc > 1 ? argv[1] : "pi.txt";
    bool automatico = argc > 2 && strcmp(argv[2], "auto") == 0;

    printf("PID: %d\n", getpid());
    fflush(stdout);
    instala_handler(SIGINT, handler_sigint, -1, 0);
    srand((unsigned)time(NULL));

    long dentro = 0;
    long total = 0;
    time_t inicio = time(NULL);
    while (!pediu_saida) {
        double x = random_zero_one();
        double y = random_zero_one();
        if (x * x + y * y <= 1.0) {
            dentro++;
        }
        total++;
        pi = 4.0 * ((double)dentro / (double)total);
        if (automatico && time(NULL) - inicio >= 1) {
            raise(SIGINT);
        }
    }
    double valor = pi;
    printf("SIGINT recebido: pi ~= %.10f (%ld pontos)\n", valor, total);
    if (salva_pi(saida, valor) != 0) {
        perror("salva_pi");
        return 1;
    }
    printf("valor salvo em %s\n", saida);
    return 0;
}
