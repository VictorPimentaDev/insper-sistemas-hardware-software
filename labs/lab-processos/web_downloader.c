#define _DARWIN_C_SOURCE
#include "downloader.h"

#include <curl/curl.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/*
 * web_downloader URL
 * web_downloader -f lista.txt [-N max_paralelo]
 *
 * Cada URL e baixada em um processo filho; no maximo N filhos ao mesmo tempo
 * (padrao N = 4). As mensagens de termino sao impressas pelo pai, uma por vez,
 * entao nunca saem embaralhadas. Ctrl+C pergunta se deve sair; se sim, mata os
 * filhos e apaga os arquivos incompletos.
 */

typedef struct {
    pid_t pid;
    char url[1024];
    char arquivo[1024];
    char resultado[1100]; /* arquivo temporario onde o filho escreve 1 ou 0 */
} tarefa_t;

static volatile sig_atomic_t ctrl_c = 0;

static void handler_sigint(int s) {
    (void)s;
    ctrl_c = 1;
}

static pid_t espera_pid(pid_t pid, int *ws, int opcoes) {
    pid_t r;
    do {
        r = waitpid(pid, ws, opcoes);
    } while (r < 0 && errno == EINTR && !ctrl_c);
    return r;
}

static void filho_baixa(const tarefa_t *t) {
    /* filhos nao tratam Ctrl+C: quem decide e o pai */
    signal(SIGINT, SIG_IGN);
    char parcial[1200];
    snprintf(parcial, sizeof(parcial), "%s.parcial.%d", t->arquivo, (int)getpid());
    bool ok = baixa_url(t->url, parcial);
    if (ok && rename(parcial, t->arquivo) != 0) {
        ok = false;
    }
    if (!ok) {
        unlink(parcial);
    }
    int fd = open(t->resultado, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        ssize_t w = write(fd, ok ? "1" : "0", 1);
        (void)w;
        close(fd);
    }
    _exit(ok ? 0 : 1);
}

static bool le_resultado(const tarefa_t *t) {
    int fd = open(t->resultado, O_RDONLY);
    char c = '0';
    if (fd >= 0) {
        ssize_t r = read(fd, &c, 1);
        (void)r;
        close(fd);
    }
    unlink(t->resultado);
    return c == '1';
}

static void pergunta_e_cancela(tarefa_t *tarefas, int n, bool *cancelado) {
    ctrl_c = 0;
    /* leitura da resposta direto do terminal com read */
    const char *pergunta = "\nDeseja realmente sair? (s/n) ";
    ssize_t w = write(STDOUT_FILENO, pergunta, strlen(pergunta));
    (void)w;
    char resp[16] = {0};
    size_t lidos = 0;
    while (lidos + 1 < sizeof(resp)) {
        ssize_t r = read(STDIN_FILENO, resp + lidos, 1);
        if (r <= 0 || resp[lidos] == '\n') {
            break;
        }
        lidos++;
    }
    if (lidos > 0 && (resp[0] == 's' || resp[0] == 'S')) {
        *cancelado = true;
        for (int i = 0; i < n; i++) {
            if (tarefas[i].pid > 0) {
                kill(tarefas[i].pid, SIGTERM);
            }
        }
    }
}

int main(int argc, char *argv[]) {
    char **urls = NULL;
    int n_urls = 0;
    int max_paralelo = 4;
    char *unica[2] = {NULL, NULL};

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            urls = le_lista_urls(argv[++i], &n_urls);
            if (urls == NULL) {
                fprintf(stderr, "erro: nao foi possivel ler a lista\n");
                return 1;
            }
        } else if (strcmp(argv[i], "-N") == 0 && i + 1 < argc) {
            max_paralelo = atoi(argv[++i]);
        } else if (argv[i][0] != '-' && unica[0] == NULL) {
            unica[0] = argv[i];
        }
    }
    if (urls == NULL) {
        if (unica[0] == NULL) {
            fprintf(stderr, "uso: %s URL | %s -f lista.txt [-N max]\n", argv[0], argv[0]);
            return 1;
        }
        urls = unica;
        n_urls = 1;
    }
    if (max_paralelo < 1) {
        max_paralelo = 1;
    }

    curl_global_init(CURL_GLOBAL_DEFAULT);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handler_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; /* sem SA_RESTART: waitpid volta com EINTR */
    sigaction(SIGINT, &sa, NULL);

    tarefa_t *tarefas = calloc((size_t)(n_urls > 0 ? n_urls : 1), sizeof(tarefa_t));
    for (int i = 0; i < n_urls; i++) {
        snprintf(tarefas[i].url, sizeof(tarefas[i].url), "%s", urls[i]);
        nome_arquivo_de_url(urls[i], tarefas[i].arquivo, sizeof(tarefas[i].arquivo));
        snprintf(tarefas[i].resultado, sizeof(tarefas[i].resultado), ".wd_result_%d_%d", (int)getpid(), i);
        tarefas[i].pid = 0;
    }

    int proxima = 0, ativos = 0, concluidas = 0;
    bool cancelado = false;
    while (concluidas < n_urls && !cancelado) {
        while (proxima < n_urls && ativos < max_paralelo && !cancelado) {
            pid_t pid = fork();
            if (pid < 0) {
                perror("fork");
                break;
            }
            if (pid == 0) {
                filho_baixa(&tarefas[proxima]);
            }
            tarefas[proxima].pid = pid;
            proxima++;
            ativos++;
        }
        if (ativos == 0) {
            break;
        }
        int ws = 0;
        pid_t r = espera_pid(-1, &ws, 0);
        if (r < 0 && ctrl_c) {
            pergunta_e_cancela(tarefas, n_urls, &cancelado);
            continue;
        }
        if (r < 0) {
            break;
        }
        ativos--;
        for (int i = 0; i < proxima; i++) {
            if (tarefas[i].pid == r) {
                tarefas[i].pid = -1;
                bool ok = le_resultado(&tarefas[i]) && WIFEXITED(ws) && WEXITSTATUS(ws) == 0;
                printf("%s %s\n", tarefas[i].url, ok ? "baixada com sucesso!" : "não pode ser baixada.");
                fflush(stdout);
                concluidas++;
                break;
            }
        }
    }

    if (cancelado) {
        /* espera os filhos mortos e apaga arquivos incompletos */
        for (int i = 0; i < proxima; i++) {
            if (tarefas[i].pid > 0) {
                espera_pid(tarefas[i].pid, NULL, 0);
                char parcial[1200];
                snprintf(parcial, sizeof(parcial), "%s.parcial.%d", tarefas[i].arquivo, (int)tarefas[i].pid);
                unlink(parcial);
            }
            unlink(tarefas[i].resultado);
        }
        printf("Downloads interrompidos; arquivos incompletos removidos.\n");
    }

    free(tarefas);
    if (urls != unica) {
        libera_urls(urls);
    }
    curl_global_cleanup();
    return cancelado ? 130 : 0;
}
