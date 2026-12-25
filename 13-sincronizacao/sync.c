#include "sync.h"

#include <stdlib.h>

static double soma_global;
static pthread_mutex_t mutex_soma = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    const double *vetor;
    int start;
    int end;
    modo_soma_t modo;
    double parcial;
} soma_parcial_args_t;

static void *soma_parcial(void *arg) {
    soma_parcial_args_t *spa = arg;
    double local = 0.0;
    for (int i = spa->start; i < spa->end; i++) {
        switch (spa->modo) {
        case SOMA_SEM_PROTECAO:
            soma_global = soma_global + spa->vetor[i];
            break;
        case SOMA_MUTEX_POR_ELEMENTO:
            pthread_mutex_lock(&mutex_soma);
            soma_global = soma_global + spa->vetor[i];
            pthread_mutex_unlock(&mutex_soma);
            break;
        case SOMA_MUTEX_POR_THREAD:
        case SOMA_PARCIAL_SEM_MUTEX:
        default:
            local += spa->vetor[i];
            break;
        }
    }
    if (spa->modo == SOMA_MUTEX_POR_THREAD) {
        pthread_mutex_lock(&mutex_soma);
        soma_global += local;
        pthread_mutex_unlock(&mutex_soma);
    }
    spa->parcial = local;
    return NULL;
}

double soma_paralela(const double *v, int n, int nthreads, modo_soma_t modo) {
    if (nthreads < 1) {
        nthreads = 1;
    }
    if (nthreads > n && n > 0) {
        nthreads = n;
    }
    pthread_t *tids = calloc((size_t)nthreads, sizeof(pthread_t));
    soma_parcial_args_t *args = calloc((size_t)nthreads, sizeof(soma_parcial_args_t));
    if (tids == NULL || args == NULL) {
        free(tids);
        free(args);
        return 0.0;
    }
    soma_global = 0.0;
    int base = n / nthreads;
    int resto = n % nthreads;
    int inicio = 0;
    for (int t = 0; t < nthreads; t++) {
        int tam = base + (t < resto ? 1 : 0);
        args[t].vetor = v;
        args[t].start = inicio;
        args[t].end = inicio + tam;
        args[t].modo = modo;
        args[t].parcial = 0.0;
        inicio += tam;
        pthread_create(&tids[t], NULL, soma_parcial, &args[t]);
    }
    double total_parciais = 0.0;
    for (int t = 0; t < nthreads; t++) {
        pthread_join(tids[t], NULL);
        total_parciais += args[t].parcial;
    }
    double resultado = modo == SOMA_PARCIAL_SEM_MUTEX ? total_parciais : soma_global;
    free(tids);
    free(args);
    return resultado;
}
