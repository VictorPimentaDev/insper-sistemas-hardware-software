#ifndef SHS_SYNC_H
#define SHS_SYNC_H

#include <pthread.h>

/*
 * Aula 17 - Sincronizacao com Mutex (soma_global.c).
 */

typedef enum {
    SOMA_SEM_PROTECAO = 0,       /* versao original: corrida de dados */
    SOMA_MUTEX_POR_ELEMENTO = 1, /* lock/unlock a cada soma */
    SOMA_MUTEX_POR_THREAD = 2,   /* acumula local e soma uma vez */
    SOMA_PARCIAL_SEM_MUTEX = 3   /* cada thread devolve sua soma parcial */
} modo_soma_t;

/* Divide v[0..n-1] entre nthreads e soma em paralelo. */
double soma_paralela(const double *v, int n, int nthreads, modo_soma_t modo);

#endif
