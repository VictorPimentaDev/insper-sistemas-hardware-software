#ifndef SHS_THREADS_H
#define SHS_THREADS_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>

/*
 * Aula 16 - Concorrencia e Threads: pthread_create, pthread_join, passagem de
 * argumentos por struct no heap e retorno de valores.
 */

typedef struct {
    int a;
    int b;
    long produto; /* preenchido pela propria thread */
    bool executou;
} mult_args_t;

/* Cria n threads; a thread i recebe a[i] e b[i] e devolve a[i]*b[i] no campo
 * produto da sua struct. Espera todas com pthread_join. Retorna 0 em sucesso. */
int multiplica_em_threads(const int *a, const int *b, int n, long *produtos);

/* Cria n threads, cada uma com seu proprio indice alocado no heap (evita o bug
 * de passar &i). ids_vistos recebe os indices observados. */
int threads_com_indices(int n, int *ids_vistos);

/* Soma 0 + 1 + ... + (n-1) usando uma thread por parcela. */
long soma_indices_threads(int n);

#endif
