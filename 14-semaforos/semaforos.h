#ifndef SHS_SEMAFOROS_H
#define SHS_SEMAFOROS_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>

/*
 * Aulas 18 e 19 - Semaforos, rendez-vous, barreira, limite de concorrencia e
 * produtor-consumidor. Revisao (Aula 20) e simulado da AF.
 *
 * Semaforo portatil feito com mutex + variavel de condicao: no macOS os
 * semaforos POSIX sem nome (sem_init) nao sao implementados e retornam ENOSYS.
 */

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    unsigned int valor;
} semaforo_t;

int semaforo_init(semaforo_t *s, unsigned int valor);
int semaforo_wait(semaforo_t *s); /* P / down */
int semaforo_post(semaforo_t *s); /* V / up */
int semaforo_destroy(semaforo_t *s);
unsigned int semaforo_valor(semaforo_t *s);

/* Barreira reutilizavel para n threads (generalizacao do rendez-vous). */
typedef struct {
    pthread_mutex_t mutex;
    semaforo_t vez;
    int n;
    int chegaram;
} barreira_t;

int barreira_init(barreira_t *b, int n);
int barreira_espera(barreira_t *b);
int barreira_destroy(barreira_t *b);

/* Registro de eventos protegido por mutex, usado para verificar ordens. */
typedef struct {
    pthread_mutex_t mutex;
    char *eventos;
    int tam;
    int cap;
} registro_t;

int registro_init(registro_t *r);
void registro_marca(registro_t *r, char evento);
int registro_posicao(const registro_t *r, char evento);
void registro_destroy(registro_t *r);

/* Aula 18: rendez-vous de duas threads. log recebe a ordem (A, B, C, D). */
int rendezvous(char log[5]);

/* Aula 18 / Atv12-barrier: n threads passam por uma barreira.
 * antes[i] e depois[i] recebem a posicao (ordem global) em que a thread i
 * registrou "antes" e "depois" da barreira. */
int barreira_n_threads(int n, int *antes, int *depois);

/* Aula 19: n threads, no maximo 'maximo' executando ao mesmo tempo.
 * *pico recebe o maior numero de threads simultaneas observado. */
int limite_concorrencia(int n, int maximo, int *pico);

/* Aula 19: M produtores e N consumidores com buffer circular de 'capacidade'.
 * Produz 'total_itens' itens no total (valores 1..total_itens).
 * *soma_consumida recebe a soma dos itens consumidos e *pico_ocupacao o maior
 * numero de itens simultaneos no buffer. */
int produtor_consumidor(int produtores, int consumidores, int capacidade, int total_itens,
                        long *soma_consumida, int *pico_ocupacao);

/* Revisao Aula 20, parte 2: 4 threads com dois rendez-vous.
 * log recebe a ordem das letras A..H. */
int revisao_sincronizacao(char log[9]);

/* Simulado AF, questao 1: A antes de B, C, D; E depois de B, C, D. */
int simulado_q1(char log[6]);

/* Simulado AF, questao 4: classifica cada palavra em uma thread, com no maximo
 * 'maximo' threads executando ao mesmo tempo. contagem[0..2] recebe quantas
 * palavras cairam em cada classe. *pico recebe o pico de threads simultaneas. */
int classifica_palavras(char *const *palavras, int n, int maximo, int contagem[3], int *pico);
int classe_da_palavra(const char *palavra);

#endif
