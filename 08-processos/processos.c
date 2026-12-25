#include "processos.h"

#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

/* Escreve/le um bloco inteiro, tratando escritas e leituras parciais. */
static bool escreve_tudo(int fd, const void *buf, size_t n) {
    const unsigned char *p = buf;
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w <= 0) {
            return false;
        }
        p += w;
        n -= (size_t)w;
    }
    return true;
}

static bool le_tudo(int fd, void *buf, size_t n) {
    unsigned char *p = buf;
    while (n > 0) {
        ssize_t r = read(fd, p, n);
        if (r <= 0) {
            return false;
        }
        p += r;
        n -= (size_t)r;
    }
    return true;
}

static pid_t espera_qualquer(int *wstatus) {
    pid_t r;
    do {
        r = wait(wstatus);
    } while (r < 0);
    return r;
}

int fork_isolamento(int inicial, int *valor_pai, int *valor_filho) {
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    int variavel = inicial;
    pid_t filho = fork();
    if (filho < 0) {
        close(fd[0]);
        close(fd[1]);
        return -1;
    }
    if (filho == 0) {
        close(fd[0]);
        variavel *= 2; /* so a copia do filho muda */
        bool ok = escreve_tudo(fd[1], &variavel, sizeof(variavel));
        close(fd[1]);
        _exit(ok ? 0 : 1);
    }
    close(fd[1]);
    int do_filho = 0;
    bool ok = le_tudo(fd[0], &do_filho, sizeof(do_filho));
    close(fd[0]);
    int ws = 0;
    espera_qualquer(&ws);
    if (!ok || !WIFEXITED(ws) || WEXITSTATUS(ws) != 0) {
        return -1;
    }
    *valor_pai = variavel;
    *valor_filho = do_filho;
    return 0;
}

int cria_n_filhos(int n, int *ids_observados) {
    if (n < 0 || ids_observados == NULL) {
        return -1;
    }
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    int processos = 1;
    ids_observados[0] = 0; /* o pai imprime 0 uma unica vez */
    for (int i = 1; i <= n; i++) {
        pid_t filho = fork();
        if (filho < 0) {
            break;
        }
        if (filho == 0) {
            /* o filho sai imediatamente: nunca volta ao laco e nunca cria netos */
            close(fd[0]);
            int meu_id = i;
            escreve_tudo(fd[1], &meu_id, sizeof(meu_id));
            close(fd[1]);
            _exit(0);
        }
    }
    close(fd[1]);
    int id = 0;
    int recebidos = 0;
    while (le_tudo(fd[0], &id, sizeof(id))) {
        if (id >= 1 && id <= n) {
            ids_observados[id] = id;
        }
        recebidos++;
    }
    close(fd[0]);
    for (int i = 0; i < recebidos; i++) {
        espera_qualquer(NULL);
    }
    processos += recebidos;
    return processos;
}

int espera_filho_com_codigo(int codigo, fim_filho_t *fim) {
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        _exit(codigo & 0xff);
    }
    int ws = 0;
    pid_t r = espera_qualquer(&ws);
    fim->pid = r;
    fim->wstatus = ws;
    return r == filho ? 0 : -1;
}

int dobro_e_metade(long x, long *dobro, double *metade, bool *dobro_eh_filho, bool *metade_eh_filho) {
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    pid_t pai = getpid();
    for (int k = 0; k < 2; k++) {
        pid_t filho = fork();
        if (filho < 0) {
            return -1;
        }
        if (filho == 0) {
            close(fd[0]);
            int tipo = k;
            long d = x * 2;
            double m = (double)x / 2.0;
            escreve_tudo(fd[1], &tipo, sizeof(tipo));
            if (k == 0) {
                escreve_tudo(fd[1], &d, sizeof(d));
            } else {
                escreve_tudo(fd[1], &m, sizeof(m));
            }
            int eh_filho = getppid() == pai ? 1 : 0;
            escreve_tudo(fd[1], &eh_filho, sizeof(eh_filho));
            close(fd[1]);
            _exit(0);
        }
    }
    close(fd[1]);
    int ok = 1;
    for (int k = 0; k < 2; k++) {
        int tipo = -1;
        int eh_filho = 0;
        if (!le_tudo(fd[0], &tipo, sizeof(tipo))) {
            ok = 0;
            break;
        }
        if (tipo == 0) {
            ok &= le_tudo(fd[0], dobro, sizeof(*dobro));
            ok &= le_tudo(fd[0], &eh_filho, sizeof(eh_filho));
            *dobro_eh_filho = eh_filho == 1;
        } else {
            ok &= le_tudo(fd[0], metade, sizeof(*metade));
            ok &= le_tudo(fd[0], &eh_filho, sizeof(eh_filho));
            *metade_eh_filho = eh_filho == 1;
        }
    }
    close(fd[0]);
    espera_qualquer(NULL);
    espera_qualquer(NULL);
    return ok ? 0 : -1;
}

int quatro_operacoes(long n1, long n2, long resultados[4]) {
    if (n2 == 0) {
        return -1;
    }
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    for (int k = 0; k < 4; k++) {
        pid_t filho = fork();
        if (filho < 0) {
            return -1;
        }
        if (filho == 0) {
            close(fd[0]);
            long r = 0;
            switch (k) {
            case 0: r = n1 - n2; break;
            case 1: r = n1 + n2; break;
            case 2: r = n1 / n2; break;
            default: r = n1 * n2; break;
            }
            escreve_tudo(fd[1], &k, sizeof(k));
            escreve_tudo(fd[1], &r, sizeof(r));
            close(fd[1]);
            _exit(0);
        }
    }
    close(fd[1]);
    int ok = 1;
    for (int k = 0; k < 4; k++) {
        int idx = -1;
        long r = 0;
        ok &= le_tudo(fd[0], &idx, sizeof(idx));
        ok &= le_tudo(fd[0], &r, sizeof(r));
        if (idx >= 0 && idx < 4) {
            resultados[idx] = r;
        }
    }
    close(fd[0]);
    for (int k = 0; k < 4; k++) {
        espera_qualquer(NULL);
    }
    return ok ? 0 : -1;
}

/* Cada processo da arvore envia (meu indice, indice de quem me criou). */
static void registra_no(int fd, int eu, int criador) {
    int par[2] = {eu, criador};
    escreve_tudo(fd, par, sizeof(par));
}

int arvore_processos(int pais[5]) {
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    registra_no(fd[1], 1, 0); /* P1, o processo original */

    pid_t p2 = fork();
    if (p2 < 0) {
        return -1;
    }
    if (p2 == 0) {
        registra_no(fd[1], 2, 1);
        close(fd[1]);
        _exit(0);
    }

    pid_t p3 = fork();
    if (p3 < 0) {
        return -1;
    }
    if (p3 == 0) {
        registra_no(fd[1], 3, 1);
        for (int k = 4; k <= 5; k++) {
            pid_t neto = fork();
            if (neto == 0) {
                registra_no(fd[1], k, 3);
                close(fd[1]);
                _exit(0);
            }
        }
        /* P3 so termina depois de P4 e P5 */
        espera_qualquer(NULL);
        espera_qualquer(NULL);
        close(fd[1]);
        _exit(0);
    }

    close(fd[1]);
    int lidos = 0;
    int par[2];
    for (int i = 0; i < 5; i++) {
        pais[i] = -1;
    }
    while (le_tudo(fd[0], par, sizeof(par))) {
        if (par[0] >= 1 && par[0] <= 5) {
            pais[par[0] - 1] = par[1];
        }
        lidos++;
    }
    close(fd[0]);
    /* P1 espera P2 e P3 (P3 ja esperou P4 e P5) */
    espera_qualquer(NULL);
    espera_qualquer(NULL);
    return lidos;
}

int filhos_do_mesmo_pai(int n, int *ordens, int *codigos) {
    if (n < 0) {
        return -1;
    }
    pid_t *pids = calloc((size_t)(n > 0 ? n : 1), sizeof(pid_t));
    if (pids == NULL) {
        return -1;
    }
    int criados = 0;
    for (int i = 1; i <= n; i++) {
        pid_t filho = fork();
        if (filho < 0) {
            break;
        }
        if (filho == 0) {
            free(pids);
            _exit(i & 0xff); /* devolve a ordem de criacao */
        }
        pids[criados++] = filho;
    }
    int ok = 1;
    for (int i = 0; i < criados; i++) {
        int ws = 0;
        pid_t r;
        do {
            r = waitpid(pids[i], &ws, 0);
        } while (r < 0);
        if (r != pids[i] || !WIFEXITED(ws)) {
            ok = 0;
            continue;
        }
        ordens[i] = i + 1;
        codigos[i] = WEXITSTATUS(ws);
    }
    free(pids);
    return ok ? criados : -1;
}

int conta_menores_paralelo(const int *a, int n, int c, int filhos, int *por_filho) {
    if (filhos <= 0 || n < 0 || n % filhos != 0) {
        return -1;
    }
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    int fatia = n / filhos;
    for (int k = 0; k < filhos; k++) {
        pid_t filho = fork();
        if (filho < 0) {
            return -1;
        }
        if (filho == 0) {
            close(fd[0]);
            int parcial = 0;
            for (int i = k * fatia; i < (k + 1) * fatia; i++) {
                if (a[i] < c) {
                    parcial++;
                }
            }
            escreve_tudo(fd[1], &k, sizeof(k));
            escreve_tudo(fd[1], &parcial, sizeof(parcial));
            close(fd[1]);
            _exit(0);
        }
    }
    close(fd[1]);
    int total = 0;
    for (int k = 0; k < filhos; k++) {
        int idx = -1;
        int parcial = 0;
        if (!le_tudo(fd[0], &idx, sizeof(idx)) || !le_tudo(fd[0], &parcial, sizeof(parcial))) {
            total = -1;
            break;
        }
        por_filho[idx] = parcial;
        total += parcial;
    }
    close(fd[0]);
    for (int k = 0; k < filhos; k++) {
        espera_qualquer(NULL);
    }
    return total;
}

int checa_filho_ainda_rodando(int *retorno_wnohang) {
    int fd[2];
    if (pipe(fd) != 0) {
        return -1;
    }
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        close(fd[1]);
        char b;
        /* bloqueia ate o pai fechar o pipe: garante que ainda esta vivo */
        while (read(fd[0], &b, 1) > 0) {
        }
        close(fd[0]);
        _exit(0);
    }
    close(fd[0]);
    int ws = 0;
    pid_t r = waitpid(filho, &ws, WNOHANG);
    *retorno_wnohang = (int)r;
    close(fd[1]); /* libera o filho */
    do {
        r = waitpid(filho, &ws, 0);
    } while (r < 0);
    return 0;
}
