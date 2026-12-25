#include "threads.h"

#include <stdlib.h>

typedef struct {
    int indice;
    int *destino;
} indice_args_t;

static void *tarefa_multiplica(void *arg) {
    mult_args_t *m = arg;
    m->produto = (long)m->a * (long)m->b;
    m->executou = true;
    return NULL;
}

int multiplica_em_threads(const int *a, const int *b, int n, long *produtos) {
    if (n < 0) {
        return -1;
    }
    if (n == 0) {
        return 0;
    }
    pthread_t *tids = calloc((size_t)n, sizeof(pthread_t));
    mult_args_t *args = calloc((size_t)n, sizeof(mult_args_t));
    if (tids == NULL || args == NULL) {
        free(tids);
        free(args);
        return -1;
    }
    int criadas = 0;
    for (int i = 0; i < n; i++) {
        args[i].a = a[i];
        args[i].b = b[i];
        args[i].produto = 0;
        args[i].executou = false;
        if (pthread_create(&tids[i], NULL, tarefa_multiplica, &args[i]) != 0) {
            break;
        }
        criadas++;
    }
    int ok = criadas == n;
    for (int i = 0; i < criadas; i++) {
        pthread_join(tids[i], NULL);
        produtos[i] = args[i].produto;
        ok = ok && args[i].executou;
    }
    free(tids);
    free(args);
    return ok ? 0 : -1;
}

static void *tarefa_indice(void *arg) {
    indice_args_t *ia = arg;
    *ia->destino = ia->indice;
    return NULL;
}

int threads_com_indices(int n, int *ids_vistos) {
    if (n <= 0) {
        return 0;
    }
    pthread_t *tids = calloc((size_t)n, sizeof(pthread_t));
    indice_args_t *args = calloc((size_t)n, sizeof(indice_args_t));
    if (tids == NULL || args == NULL) {
        free(tids);
        free(args);
        return -1;
    }
    for (int i = 0; i < n; i++) {
        ids_vistos[i] = -1;
        args[i].indice = i;
        args[i].destino = &ids_vistos[i];
        pthread_create(&tids[i], NULL, tarefa_indice, &args[i]);
    }
    for (int i = 0; i < n; i++) {
        pthread_join(tids[i], NULL);
    }
    free(tids);
    free(args);
    return n;
}

typedef struct {
    long parcela;
    long resultado;
} parcela_args_t;

static void *tarefa_parcela(void *arg) {
    parcela_args_t *p = arg;
    p->resultado = p->parcela;
    return NULL;
}

long soma_indices_threads(int n) {
    if (n <= 0) {
        return 0;
    }
    pthread_t *tids = calloc((size_t)n, sizeof(pthread_t));
    parcela_args_t *args = calloc((size_t)n, sizeof(parcela_args_t));
    if (tids == NULL || args == NULL) {
        free(tids);
        free(args);
        return -1;
    }
    for (int i = 0; i < n; i++) {
        args[i].parcela = i;
        pthread_create(&tids[i], NULL, tarefa_parcela, &args[i]);
    }
    long soma = 0;
    for (int i = 0; i < n; i++) {
        pthread_join(tids[i], NULL);
        soma += args[i].resultado;
    }
    free(tids);
    free(args);
    return soma;
}
