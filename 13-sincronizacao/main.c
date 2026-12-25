#include "sync.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double agora(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

int main(void) {
    int n = 2000000;
    double *v = malloc(sizeof(double) * (size_t)n);
    double esperado = 0.0;
    for (int i = 0; i < n; i++) {
        v[i] = 1.0 + (i % 7) * 0.5;
        esperado += v[i];
    }
    printf("vetor com %d doubles, soma sequencial = %.1f, 4 threads\n", n, esperado);

    const char *nomes[] = {"sem protecao (corrida)", "mutex por elemento", "mutex por thread", "parciais sem mutex"};
    for (int modo = 0; modo < 4; modo++) {
        double t0 = agora();
        double r = soma_paralela(v, n, 4, (modo_soma_t)modo);
        double dt = agora() - t0;
        printf("%-24s soma = %12.1f  %s  tempo = %.4f s\n", nomes[modo], r,
               r == esperado ? "(correto)" : "(ERRADO) ", dt);
    }
    free(v);
    return 0;
}
