#include "semaforos.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* ---------- semaforo portatil ---------- */

int semaforo_init(semaforo_t *s, unsigned int valor) {
    s->valor = valor;
    int rc = pthread_mutex_init(&s->mutex, NULL);
    if (rc != 0) {
        return rc;
    }
    rc = pthread_cond_init(&s->cond, NULL);
    if (rc != 0) {
        pthread_mutex_destroy(&s->mutex);
    }
    return rc;
}

int semaforo_wait(semaforo_t *s) {
    pthread_mutex_lock(&s->mutex);
    while (s->valor == 0) {
        pthread_cond_wait(&s->cond, &s->mutex);
    }
    s->valor--;
    pthread_mutex_unlock(&s->mutex);
    return 0;
}

int semaforo_post(semaforo_t *s) {
    pthread_mutex_lock(&s->mutex);
    s->valor++;
    pthread_cond_signal(&s->cond);
    pthread_mutex_unlock(&s->mutex);
    return 0;
}

int semaforo_destroy(semaforo_t *s) {
    pthread_cond_destroy(&s->cond);
    pthread_mutex_destroy(&s->mutex);
    return 0;
}

unsigned int semaforo_valor(semaforo_t *s) {
    pthread_mutex_lock(&s->mutex);
    unsigned int v = s->valor;
    pthread_mutex_unlock(&s->mutex);
    return v;
}

/* ---------- barreira ---------- */

int barreira_init(barreira_t *b, int n) {
    b->n = n;
    b->chegaram = 0;
    pthread_mutex_init(&b->mutex, NULL);
    return semaforo_init(&b->vez, 0);
}

int barreira_espera(barreira_t *b) {
    pthread_mutex_lock(&b->mutex);
    b->chegaram++;
    if (b->chegaram == b->n) {
        /* a ultima libera as outras n - 1 e zera para reutilizar */
        b->chegaram = 0;
        pthread_mutex_unlock(&b->mutex);
        for (int i = 0; i < b->n - 1; i++) {
            semaforo_post(&b->vez);
        }
        return 0;
    }
    pthread_mutex_unlock(&b->mutex);
    semaforo_wait(&b->vez);
    return 0;
}

int barreira_destroy(barreira_t *b) {
    semaforo_destroy(&b->vez);
    pthread_mutex_destroy(&b->mutex);
    return 0;
}

/* ---------- registro ---------- */

int registro_init(registro_t *r) {
    r->cap = 16;
    r->tam = 0;
    r->eventos = calloc((size_t)r->cap, 1);
    pthread_mutex_init(&r->mutex, NULL);
    return r->eventos == NULL ? -1 : 0;
}

void registro_marca(registro_t *r, char evento) {
    pthread_mutex_lock(&r->mutex);
    if (r->tam + 1 >= r->cap) {
        int nova = r->cap * 2;
        char *p = realloc(r->eventos, (size_t)nova);
        if (p != NULL) {
            r->eventos = p;
            r->cap = nova;
        }
    }
    if (r->tam + 1 < r->cap) {
        r->eventos[r->tam++] = evento;
        r->eventos[r->tam] = '\0';
    }
    pthread_mutex_unlock(&r->mutex);
}

int registro_posicao(const registro_t *r, char evento) {
    for (int i = 0; i < r->tam; i++) {
        if (r->eventos[i] == evento) {
            return i;
        }
    }
    return -1;
}

void registro_destroy(registro_t *r) {
    free(r->eventos);
    pthread_mutex_destroy(&r->mutex);
}

/* ---------- rendez-vous ---------- */

typedef struct {
    semaforo_t *s1;
    semaforo_t *s2;
    registro_t *log;
} rdv_args_t;

static void *rdv_thread1(void *arg) {
    rdv_args_t *a = arg;
    registro_marca(a->log, 'A');
    semaforo_post(a->s1); /* avisa que chegou */
    semaforo_wait(a->s2); /* espera a outra chegar */
    registro_marca(a->log, 'C');
    return NULL;
}

static void *rdv_thread2(void *arg) {
    rdv_args_t *a = arg;
    registro_marca(a->log, 'B');
    semaforo_post(a->s2);
    semaforo_wait(a->s1);
    registro_marca(a->log, 'D');
    return NULL;
}

int rendezvous(char log[5]) {
    semaforo_t s1, s2;
    semaforo_init(&s1, 0);
    semaforo_init(&s2, 0);
    registro_t reg;
    registro_init(&reg);
    rdv_args_t args = {&s1, &s2, &reg};
    pthread_t t1, t2;
    pthread_create(&t1, NULL, rdv_thread1, &args);
    pthread_create(&t2, NULL, rdv_thread2, &args);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    memcpy(log, reg.eventos, (size_t)reg.tam + 1);
    log[4] = '\0';
    registro_destroy(&reg);
    semaforo_destroy(&s1);
    semaforo_destroy(&s2);
    return 0;
}

/* ---------- barreira com n threads ---------- */

typedef struct {
    int id;
    barreira_t *barreira;
    registro_t *log;
    int *antes;
    int *depois;
} barreira_args_t;

static void *tarefa_barreira(void *arg) {
    barreira_args_t *a = arg;
    registro_marca(a->log, 'a');
    pthread_mutex_lock(&a->log->mutex);
    a->antes[a->id] = a->log->tam - 1;
    pthread_mutex_unlock(&a->log->mutex);

    barreira_espera(a->barreira);

    registro_marca(a->log, 'd');
    pthread_mutex_lock(&a->log->mutex);
    a->depois[a->id] = a->log->tam - 1;
    pthread_mutex_unlock(&a->log->mutex);
    return NULL;
}

int barreira_n_threads(int n, int *antes, int *depois) {
    if (n < 1) {
        return -1;
    }
    barreira_t b;
    barreira_init(&b, n);
    registro_t log;
    registro_init(&log);
    pthread_t *tids = calloc((size_t)n, sizeof(pthread_t));
    barreira_args_t *args = calloc((size_t)n, sizeof(barreira_args_t));
    for (int i = 0; i < n; i++) {
        args[i] = (barreira_args_t){i, &b, &log, antes, depois};
        pthread_create(&tids[i], NULL, tarefa_barreira, &args[i]);
    }
    for (int i = 0; i < n; i++) {
        pthread_join(tids[i], NULL);
    }
    free(tids);
    free(args);
    registro_destroy(&log);
    barreira_destroy(&b);
    return 0;
}

/* ---------- limite de concorrencia ---------- */

typedef struct {
    semaforo_t *vagas;
    pthread_mutex_t *mutex;
    int *ativas;
    int *pico;
} limite_args_t;

static void *tarefa_limitada(void *arg) {
    limite_args_t *a = arg;
    semaforo_wait(a->vagas);
    pthread_mutex_lock(a->mutex);
    (*a->ativas)++;
    if (*a->ativas > *a->pico) {
        *a->pico = *a->ativas;
    }
    pthread_mutex_unlock(a->mutex);

    usleep(2000); /* simula trabalho */

    pthread_mutex_lock(a->mutex);
    (*a->ativas)--;
    pthread_mutex_unlock(a->mutex);
    semaforo_post(a->vagas);
    return NULL;
}

int limite_concorrencia(int n, int maximo, int *pico) {
    if (n < 1 || maximo < 1) {
        return -1;
    }
    semaforo_t vagas;
    semaforo_init(&vagas, (unsigned int)maximo);
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    int ativas = 0;
    *pico = 0;
    limite_args_t args = {&vagas, &mutex, &ativas, pico};
    pthread_t *tids = calloc((size_t)n, sizeof(pthread_t));
    for (int i = 0; i < n; i++) {
        pthread_create(&tids[i], NULL, tarefa_limitada, &args);
    }
    for (int i = 0; i < n; i++) {
        pthread_join(tids[i], NULL);
    }
    free(tids);
    pthread_mutex_destroy(&mutex);
    semaforo_destroy(&vagas);
    return 0;
}

/* ---------- produtor-consumidor ---------- */

typedef struct {
    int *buffer;
    int capacidade;
    int inicio;
    int fim;
    int ocupacao;
    int pico;
    semaforo_t vazios; /* vagas livres, inicia com capacidade */
    semaforo_t cheios; /* itens disponiveis, inicia com 0 */
    pthread_mutex_t mutex;
    int proximo_item;  /* proximo valor a produzir */
    int total;
    int consumidos;
    long soma;
} pc_t;

typedef struct {
    pc_t *pc;
} pc_args_t;

static void *produtor(void *arg) {
    pc_t *pc = ((pc_args_t *)arg)->pc;
    for (;;) {
        pthread_mutex_lock(&pc->mutex);
        if (pc->proximo_item > pc->total) {
            pthread_mutex_unlock(&pc->mutex);
            break;
        }
        int item = pc->proximo_item++;
        pthread_mutex_unlock(&pc->mutex);

        semaforo_wait(&pc->vazios);
        pthread_mutex_lock(&pc->mutex);
        pc->buffer[pc->fim] = item;
        pc->fim = (pc->fim + 1) % pc->capacidade;
        pc->ocupacao++;
        if (pc->ocupacao > pc->pico) {
            pc->pico = pc->ocupacao;
        }
        pthread_mutex_unlock(&pc->mutex);
        semaforo_post(&pc->cheios);
    }
    return NULL;
}

static void *consumidor(void *arg) {
    pc_t *pc = ((pc_args_t *)arg)->pc;
    for (;;) {
        semaforo_wait(&pc->cheios);
        pthread_mutex_lock(&pc->mutex);
        if (pc->consumidos >= pc->total) {
            /* sentinela de encerramento: repassa para o proximo consumidor */
            pthread_mutex_unlock(&pc->mutex);
            semaforo_post(&pc->cheios);
            break;
        }
        int item = pc->buffer[pc->inicio];
        pc->inicio = (pc->inicio + 1) % pc->capacidade;
        pc->ocupacao--;
        pc->consumidos++;
        pc->soma += item;
        bool ultimo = pc->consumidos == pc->total;
        pthread_mutex_unlock(&pc->mutex);
        semaforo_post(&pc->vazios);
        if (ultimo) {
            semaforo_post(&pc->cheios); /* acorda os consumidores restantes com a sentinela */
            break;
        }
    }
    return NULL;
}

int produtor_consumidor(int produtores, int consumidores, int capacidade, int total_itens,
                        long *soma_consumida, int *pico_ocupacao) {
    if (produtores < 1 || consumidores < 1 || capacidade < 1 || total_itens < 0) {
        return -1;
    }
    pc_t pc;
    pc.buffer = calloc((size_t)capacidade, sizeof(int));
    if (pc.buffer == NULL) {
        return -1;
    }
    pc.capacidade = capacidade;
    pc.inicio = pc.fim = pc.ocupacao = pc.pico = 0;
    semaforo_init(&pc.vazios, (unsigned int)capacidade);
    semaforo_init(&pc.cheios, 0);
    pthread_mutex_init(&pc.mutex, NULL);
    pc.proximo_item = 1;
    pc.total = total_itens;
    pc.consumidos = 0;
    pc.soma = 0;

    pc_args_t args = {&pc};
    pthread_t *tp = calloc((size_t)produtores, sizeof(pthread_t));
    pthread_t *tc = calloc((size_t)consumidores, sizeof(pthread_t));
    if (total_itens == 0) {
        /* nada a produzir: so acorda consumidores com a sentinela */
        semaforo_post(&pc.cheios);
    }
    for (int i = 0; i < produtores; i++) {
        pthread_create(&tp[i], NULL, produtor, &args);
    }
    for (int i = 0; i < consumidores; i++) {
        pthread_create(&tc[i], NULL, consumidor, &args);
    }
    for (int i = 0; i < produtores; i++) {
        pthread_join(tp[i], NULL);
    }
    for (int i = 0; i < consumidores; i++) {
        pthread_join(tc[i], NULL);
    }
    *soma_consumida = pc.soma;
    *pico_ocupacao = pc.pico;
    int consumidos = pc.consumidos;
    free(tp);
    free(tc);
    free(pc.buffer);
    semaforo_destroy(&pc.vazios);
    semaforo_destroy(&pc.cheios);
    pthread_mutex_destroy(&pc.mutex);
    return consumidos;
}

/* ---------- revisao Aula 20, parte 2 ----------
 *
 * Thread 1: A ; rendez-vous(T1,T2) ; C
 * Thread 2: B ; rendez-vous(T1,T2) ; rendez-vous(T2,T3,T4) ; D
 * Thread 3: E ; rendez-vous(T2,T3,T4) ; F
 * Thread 4: G ; rendez-vous(T2,T3,T4) ; H
 *
 * Rendez-vous de k threads com semaforos: cada uma faz post no proprio
 * semaforo e wait nos semaforos das outras k - 1.
 */

typedef struct {
    semaforo_t sA, sB;       /* chegada de T1 e T2 no primeiro rendez-vous */
    semaforo_t sB2, sE, sG;  /* chegada de T2, T3 e T4 no segundo */
    registro_t *log;
} rev_args_t;

static void *rev_t1(void *arg) {
    rev_args_t *a = arg;
    registro_marca(a->log, 'A');
    semaforo_post(&a->sA);
    semaforo_wait(&a->sB);
    registro_marca(a->log, 'C');
    return NULL;
}

static void *rev_t2(void *arg) {
    rev_args_t *a = arg;
    registro_marca(a->log, 'B');
    semaforo_post(&a->sB);
    semaforo_wait(&a->sA);
    /* cada participante avisa os outros 2: 2 posts no proprio semaforo */
    semaforo_post(&a->sB2);
    semaforo_post(&a->sB2);
    semaforo_wait(&a->sE);
    semaforo_wait(&a->sG);
    registro_marca(a->log, 'D');
    return NULL;
}

static void *rev_t3(void *arg) {
    rev_args_t *a = arg;
    registro_marca(a->log, 'E');
    semaforo_post(&a->sE);
    semaforo_post(&a->sE);
    semaforo_wait(&a->sB2);
    semaforo_wait(&a->sG);
    registro_marca(a->log, 'F');
    return NULL;
}

static void *rev_t4(void *arg) {
    rev_args_t *a = arg;
    registro_marca(a->log, 'G');
    semaforo_post(&a->sG);
    semaforo_post(&a->sG);
    semaforo_wait(&a->sB2);
    semaforo_wait(&a->sE);
    registro_marca(a->log, 'H');
    return NULL;
}

int revisao_sincronizacao(char log[9]) {
    rev_args_t a;
    semaforo_init(&a.sA, 0);
    semaforo_init(&a.sB, 0);
    semaforo_init(&a.sB2, 0);
    semaforo_init(&a.sE, 0);
    semaforo_init(&a.sG, 0);
    registro_t reg;
    registro_init(&reg);
    a.log = &reg;
    pthread_t t[4];
    pthread_create(&t[0], NULL, rev_t1, &a);
    pthread_create(&t[1], NULL, rev_t2, &a);
    pthread_create(&t[2], NULL, rev_t3, &a);
    pthread_create(&t[3], NULL, rev_t4, &a);
    for (int i = 0; i < 4; i++) {
        pthread_join(t[i], NULL);
    }
    memcpy(log, reg.eventos, (size_t)reg.tam + 1);
    log[8] = '\0';
    registro_destroy(&reg);
    semaforo_destroy(&a.sA);
    semaforo_destroy(&a.sB);
    semaforo_destroy(&a.sB2);
    semaforo_destroy(&a.sE);
    semaforo_destroy(&a.sG);
    return 0;
}

/* ---------- simulado AF, questao 1 ----------
 * A (T1) antes de B, C, D (T2, T3, T4); E (T1) depois de B, C, D.
 */

typedef struct {
    semaforo_t a_pronto;          /* T1 terminou A */
    semaforo_t b_pronto, c_pronto, d_pronto; /* T2, T3, T4 terminaram */
    registro_t *log;
} q1_args_t;

static void *q1_t1(void *arg) {
    q1_args_t *a = arg;
    registro_marca(a->log, 'A');
    semaforo_post(&a->a_pronto);
    semaforo_post(&a->a_pronto);
    semaforo_post(&a->a_pronto);
    semaforo_wait(&a->b_pronto);
    semaforo_wait(&a->c_pronto);
    semaforo_wait(&a->d_pronto);
    registro_marca(a->log, 'E');
    return NULL;
}

static void *q1_t2(void *arg) {
    q1_args_t *a = arg;
    semaforo_wait(&a->a_pronto);
    registro_marca(a->log, 'B');
    semaforo_post(&a->b_pronto);
    return NULL;
}

static void *q1_t3(void *arg) {
    q1_args_t *a = arg;
    semaforo_wait(&a->a_pronto);
    registro_marca(a->log, 'C');
    semaforo_post(&a->c_pronto);
    return NULL;
}

static void *q1_t4(void *arg) {
    q1_args_t *a = arg;
    semaforo_wait(&a->a_pronto);
    registro_marca(a->log, 'D');
    semaforo_post(&a->d_pronto);
    return NULL;
}

int simulado_q1(char log[6]) {
    q1_args_t a;
    semaforo_init(&a.a_pronto, 0);
    semaforo_init(&a.b_pronto, 0);
    semaforo_init(&a.c_pronto, 0);
    semaforo_init(&a.d_pronto, 0);
    registro_t reg;
    registro_init(&reg);
    a.log = &reg;
    pthread_t t[4];
    void *(*fns[4])(void *) = {q1_t1, q1_t2, q1_t3, q1_t4};
    for (int i = 0; i < 4; i++) {
        pthread_create(&t[i], NULL, fns[i], &a);
    }
    for (int i = 0; i < 4; i++) {
        pthread_join(t[i], NULL);
    }
    memcpy(log, reg.eventos, (size_t)reg.tam + 1);
    log[5] = '\0';
    registro_destroy(&reg);
    semaforo_destroy(&a.a_pronto);
    semaforo_destroy(&a.b_pronto);
    semaforo_destroy(&a.c_pronto);
    semaforo_destroy(&a.d_pronto);
    return 0;
}

/* ---------- simulado AF, questao 4 ---------- */

int classe_da_palavra(const char *palavra) {
    int soma = 157;
    for (int i = 0; palavra[i] != '\0'; i++) {
        soma += (unsigned char)palavra[i];
    }
    return soma % 3;
}

typedef struct {
    const char *palavra;
    int res;
    semaforo_t *vagas;
    pthread_mutex_t *mutex;
    int *ativas;
    int *pico;
} class_args_t;

static void *classifier_thread(void *arg) {
    class_args_t *a = arg;
    semaforo_wait(a->vagas); /* espera sua vez se ja ha 'maximo' executando */
    pthread_mutex_lock(a->mutex);
    (*a->ativas)++;
    if (*a->ativas > *a->pico) {
        *a->pico = *a->ativas;
    }
    pthread_mutex_unlock(a->mutex);

    a->res = classe_da_palavra(a->palavra);
    usleep(1000);

    pthread_mutex_lock(a->mutex);
    (*a->ativas)--;
    pthread_mutex_unlock(a->mutex);
    semaforo_post(a->vagas);
    return NULL;
}

int classifica_palavras(char *const *palavras, int n, int maximo, int contagem[3], int *pico) {
    if (maximo < 1) {
        return -1;
    }
    contagem[0] = contagem[1] = contagem[2] = 0;
    *pico = 0;
    if (n <= 0) {
        return 0;
    }
    semaforo_t vagas;
    semaforo_init(&vagas, (unsigned int)maximo);
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    int ativas = 0;
    pthread_t *tids = calloc((size_t)n, sizeof(pthread_t));
    class_args_t *args = calloc((size_t)n, sizeof(class_args_t));
    for (int i = 0; i < n; i++) {
        args[i].palavra = palavras[i];
        args[i].res = -1;
        args[i].vagas = &vagas;
        args[i].mutex = &mutex;
        args[i].ativas = &ativas;
        args[i].pico = pico;
        pthread_create(&tids[i], NULL, classifier_thread, &args[i]);
    }
    for (int i = 0; i < n; i++) {
        pthread_join(tids[i], NULL);
        if (args[i].res >= 0 && args[i].res <= 2) {
            contagem[args[i].res]++;
        }
    }
    free(tids);
    free(args);
    pthread_mutex_destroy(&mutex);
    semaforo_destroy(&vagas);
    return n;
}
