#include "sort_merge.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool escreve_tudo(int fd, const char *buf, size_t n) {
    while (n > 0) {
        ssize_t w = write(fd, buf, n);
        if (w < 0 && errno == EINTR) {
            continue;
        }
        if (w <= 0) {
            return false;
        }
        buf += w;
        n -= (size_t)w;
    }
    return true;
}

/* le o arquivo inteiro para memoria usando apenas read */
static char *le_arquivo_todo(int fd, size_t *tam_out) {
    size_t cap = 4096, tam = 0;
    char *dados = malloc(cap);
    if (dados == NULL) {
        return NULL;
    }
    for (;;) {
        if (tam + 1 >= cap) {
            cap *= 2;
            char *novo = realloc(dados, cap);
            if (novo == NULL) {
                free(dados);
                return NULL;
            }
            dados = novo;
        }
        ssize_t r = read(fd, dados + tam, cap - tam - 1);
        if (r < 0 && errno == EINTR) {
            continue;
        }
        if (r < 0) {
            free(dados);
            return NULL;
        }
        if (r == 0) {
            break;
        }
        tam += (size_t)r;
    }
    dados[tam] = '\0';
    *tam_out = tam;
    return dados;
}

static long *texto_para_inteiros(const char *dados, long *n) {
    long cap = 64, qtd = 0;
    long *v = malloc(sizeof(long) * (size_t)cap);
    if (v == NULL) {
        return NULL;
    }
    const char *p = dados;
    while (*p != '\0') {
        while (*p == '\n' || *p == '\r' || *p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        char *fim;
        long x = strtol(p, &fim, 10);
        if (fim == p) {
            break;
        }
        if (qtd == cap) {
            cap *= 2;
            long *novo = realloc(v, sizeof(long) * (size_t)cap);
            if (novo == NULL) {
                free(v);
                return NULL;
            }
            v = novo;
        }
        v[qtd++] = x;
        p = fim;
    }
    *n = qtd;
    return v;
}

long *le_inteiros(const char *caminho, long *n) {
    int fd = open(caminho, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }
    size_t tam = 0;
    char *dados = le_arquivo_todo(fd, &tam);
    close(fd);
    if (dados == NULL) {
        return NULL;
    }
    long *v = texto_para_inteiros(dados, n);
    free(dados);
    return v;
}

bool escreve_inteiros(const char *caminho, const long *v, long n) {
    int fd = open(caminho, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        return false;
    }
    bool ok = true;
    char buf[32];
    for (long i = 0; i < n && ok; i++) {
        int len = snprintf(buf, sizeof(buf), "%ld\n", v[i]);
        ok = escreve_tudo(fd, buf, (size_t)len);
    }
    close(fd);
    return ok;
}

static int compara_long(const void *a, const void *b) {
    long x = *(const long *)a;
    long y = *(const long *)b;
    return (x > y) - (x < y);
}

typedef struct {
    int idx;
    int nthreads;
    const char *entrada;
    const char *dir;
    long inicio_linha; /* primeira linha do bloco (0-based) */
    long qtd_linhas;
    long ordenados;
    bool ok;
} sort_args_t;

/* Cada thread abre o arquivo por conta propria (descritor proprio, offset
 * proprio), pula ate sua primeira linha e le qtd_linhas inteiros. */
static void *thread_sort(void *arg) {
    sort_args_t *a = arg;
    a->ok = false;
    int fd = open(a->entrada, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }
    size_t tam = 0;
    char *dados = le_arquivo_todo(fd, &tam);
    close(fd);
    if (dados == NULL) {
        return NULL;
    }
    /* posiciona no inicio da linha inicio_linha */
    const char *p = dados;
    for (long linha = 0; linha < a->inicio_linha && *p != '\0'; linha++) {
        const char *nl = strchr(p, '\n');
        p = nl == NULL ? p + strlen(p) : nl + 1;
    }
    long n = 0;
    long *v = texto_para_inteiros(p, &n);
    free(dados);
    if (v == NULL) {
        return NULL;
    }
    if (n > a->qtd_linhas) {
        n = a->qtd_linhas;
    }
    qsort(v, (size_t)n, sizeof(long), compara_long);
    char caminho[1024];
    snprintf(caminho, sizeof(caminho), "%s/sort_%d.txt", a->dir, a->idx);
    a->ok = escreve_inteiros(caminho, v, n);
    a->ordenados = n;
    free(v);
    return NULL;
}

int fase_sort(const char *entrada, int nthreads, const char *dir, long *tamanhos) {
    if (nthreads < 1) {
        return -1;
    }
    long total = 0;
    long *todos = le_inteiros(entrada, &total);
    if (todos == NULL) {
        return -1;
    }
    free(todos);

    pthread_t *tids = calloc((size_t)nthreads, sizeof(pthread_t));
    sort_args_t *args = calloc((size_t)nthreads, sizeof(sort_args_t));
    if (tids == NULL || args == NULL) {
        free(tids);
        free(args);
        return -1;
    }
    long base = total / nthreads;
    long inicio = 0;
    for (int i = 0; i < nthreads; i++) {
        /* as primeiras nthreads-1 ficam com base itens; a ultima com o resto */
        long qtd = i == nthreads - 1 ? total - inicio : base;
        args[i] = (sort_args_t){i, nthreads, entrada, dir, inicio, qtd, 0, false};
        inicio += qtd;
        pthread_create(&tids[i], NULL, thread_sort, &args[i]);
    }
    int ok = 1;
    for (int i = 0; i < nthreads; i++) {
        pthread_join(tids[i], NULL);
        tamanhos[i] = args[i].ordenados;
        ok = ok && args[i].ok;
    }
    free(tids);
    free(args);
    return ok ? 0 : -1;
}

/* ---------- merge ---------- */

typedef struct {
    const char *arq_a;
    const char *arq_b;
    char saida[1024];
    bool ok;
} merge_args_t;

static void *thread_merge(void *arg) {
    merge_args_t *m = arg;
    long na = 0, nb = 0;
    long *a = le_inteiros(m->arq_a, &na);
    long *b = m->arq_b != NULL ? le_inteiros(m->arq_b, &nb) : calloc(1, sizeof(long));
    if (a == NULL || b == NULL) {
        free(a);
        free(b);
        m->ok = false;
        return NULL;
    }
    long *saida = malloc(sizeof(long) * (size_t)(na + nb > 0 ? na + nb : 1));
    long i = 0, j = 0, k = 0;
    while (i < na && j < nb) {
        saida[k++] = a[i] <= b[j] ? a[i++] : b[j++];
    }
    while (i < na) {
        saida[k++] = a[i++];
    }
    while (j < nb) {
        saida[k++] = b[j++];
    }
    m->ok = saida != NULL && escreve_inteiros(m->saida, saida, k);
    free(a);
    free(b);
    free(saida);
    return NULL;
}

int fase_merge(int nthreads, const char *dir, char *final, int tam_final) {
    if (nthreads < 1 || (nthreads & (nthreads - 1)) != 0) {
        return -1; /* precisa ser potencia de 2 */
    }
    char (*atuais)[1024] = calloc((size_t)nthreads, sizeof(*atuais));
    if (atuais == NULL) {
        return -1;
    }
    int qtd = nthreads;
    for (int i = 0; i < qtd; i++) {
        snprintf(atuais[i], sizeof(atuais[i]), "%s/sort_%d.txt", dir, i);
    }
    while (qtd > 1) {
        int grupos = qtd / 2;
        pthread_t *tids = calloc((size_t)grupos, sizeof(pthread_t));
        merge_args_t *args = calloc((size_t)grupos, sizeof(merge_args_t));
        char (*proximos)[1024] = calloc((size_t)grupos, sizeof(*proximos));
        for (int g = 0; g < grupos; g++) {
            args[g].arq_a = atuais[2 * g];
            args[g].arq_b = atuais[2 * g + 1];
            snprintf(args[g].saida, sizeof(args[g].saida), "%s/%d%d.txt", dir, grupos, g);
            args[g].ok = false;
            pthread_create(&tids[g], NULL, thread_merge, &args[g]);
        }
        int ok = 1;
        for (int g = 0; g < grupos; g++) {
            pthread_join(tids[g], NULL);
            ok = ok && args[g].ok;
            snprintf(proximos[g], sizeof(proximos[g]), "%s", args[g].saida);
        }
        free(tids);
        free(args);
        free(atuais);
        atuais = proximos;
        qtd = grupos;
        if (!ok) {
            free(atuais);
            return -1;
        }
    }
    snprintf(final, (size_t)tam_final, "%s", atuais[0]);
    free(atuais);
    return 0;
}

bool esta_ordenado(const char *caminho, long n) {
    long qtd = 0;
    long *v = le_inteiros(caminho, &qtd);
    if (v == NULL) {
        return false;
    }
    bool ok = n < 0 || qtd == n;
    for (long i = 1; i < qtd && ok; i++) {
        ok = v[i - 1] <= v[i];
    }
    free(v);
    return ok;
}
