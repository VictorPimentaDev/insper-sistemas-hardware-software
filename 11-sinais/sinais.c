#include "sinais.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

volatile sig_atomic_t contador_sigusr1 = 0;
volatile sig_atomic_t contador_sigusr2 = 0;

static char log_eventos[8];
static volatile sig_atomic_t pos_log = 0;

static void registra(char evento) {
    if (pos_log < (sig_atomic_t)(sizeof(log_eventos) - 1)) {
        log_eventos[pos_log++] = evento;
    }
}

void handler_conta_sigusr1(int sinal) {
    (void)sinal;
    contador_sigusr1++;
    registra('1');
    /* dispara o segundo sinal enquanto este handler ainda esta rodando */
    raise(SIGUSR2);
    /* da tempo de o SIGUSR2 ser entregue aqui, se nao estiver bloqueado */
    for (volatile long i = 0; i < 20000000L; i++) {
    }
    registra('a');
}

void handler_conta_sigusr2(int sinal) {
    (void)sinal;
    contador_sigusr2++;
    registra('2');
    registra('b');
}

int instala_handler(int sinal, void (*handler)(int), int bloquear, int flags) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    if (bloquear >= 0) {
        sigaddset(&sa.sa_mask, bloquear);
    }
    sa.sa_flags = flags;
    return sigaction(sinal, &sa, NULL);
}

static pid_t espera(pid_t pid, int *ws) {
    pid_t r;
    do {
        r = waitpid(pid, ws, 0);
    } while (r < 0 && errno == EINTR);
    return r;
}

static void descreve(pid_t pid, int ws, status_filho_t *st) {
    st->pid = pid;
    st->saiu_normalmente = WIFEXITED(ws) != 0;
    st->codigo_saida = st->saiu_normalmente ? WEXITSTATUS(ws) : -1;
    st->morto_por_sinal = WIFSIGNALED(ws) != 0;
    st->sinal = st->morto_por_sinal ? WTERMSIG(ws) : 0;
}

int filho_termina_normal(int codigo, status_filho_t *st) {
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        _exit(codigo & 0xff);
    }
    int ws = 0;
    pid_t r = espera(filho, &ws);
    descreve(r, ws, st);
    return 0;
}

int filho_termina_por_sinal(int sinal, status_filho_t *st) {
    int pronto[2];
    if (pipe(pronto) != 0) {
        return -1;
    }
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        close(pronto[0]);
        /* avisa o pai que ja esta rodando e espera o sinal */
        char b = 'x';
        ssize_t w = write(pronto[1], &b, 1);
        (void)w;
        close(pronto[1]);
        for (;;) {
            pause();
        }
    }
    close(pronto[1]);
    char b;
    ssize_t r = read(pronto[0], &b, 1);
    (void)r;
    close(pronto[0]);
    if (kill(filho, sinal) != 0) {
        return -1;
    }
    int ws = 0;
    pid_t p = espera(filho, &ws);
    descreve(p, ws, st);
    return 0;
}

unsigned int dorme_completo(unsigned int segundos) {
    unsigned int restante = segundos;
    unsigned int dormido = 0;
    while (restante > 0) {
        unsigned int faltou = sleep(restante);
        dormido += restante - faltou;
        restante = faltou;
    }
    return dormido;
}

int sinais_aninhados(bool bloquear, char log[8]) {
    contador_sigusr1 = 0;
    contador_sigusr2 = 0;
    pos_log = 0;
    memset(log_eventos, 0, sizeof(log_eventos));

    if (instala_handler(SIGUSR1, handler_conta_sigusr1, bloquear ? SIGUSR2 : -1, 0) != 0 ||
        instala_handler(SIGUSR2, handler_conta_sigusr2, bloquear ? SIGUSR1 : -1, 0) != 0) {
        return -1;
    }
    raise(SIGUSR1);
    /* se SIGUSR2 estava bloqueado durante o handler, ele chega agora */
    instala_handler(SIGUSR1, SIG_DFL, -1, 0);
    instala_handler(SIGUSR2, SIG_DFL, -1, 0);

    memcpy(log, log_eventos, sizeof(log_eventos));
    log[7] = '\0';
    return (int)pos_log;
}

int salva_pi(const char *caminho, double valor) {
    int fd = open(caminho, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        return -1;
    }
    char texto[64];
    int n = snprintf(texto, sizeof(texto), "%.10f\n", valor);
    int ok = n > 0 && write(fd, texto, (size_t)n) == n;
    close(fd);
    return ok ? 0 : -1;
}
