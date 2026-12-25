#include "sinais.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* Aula 15: o programa so termina no terceiro Ctrl+C (SIGINT), e termina pelo
 * proprio sinal (SIG_DFL + kill), para o shell saber que foi interrompido.
 * Uso: tres_ctrl_c [auto]  -- com "auto" o processo envia os 3 SIGINT sozinho. */
static volatile sig_atomic_t contador = 0;

static void escreve_msg(const char *s) {
    size_t n = 0;
    while (s[n] != '\0') {
        n++;
    }
    ssize_t w = write(STDOUT_FILENO, s, n); /* write e async-signal-safe */
    (void)w;
}

static void handler_sigint(int sinal) {
    (void)sinal;
    contador++;
    escreve_msg("Chamou Ctrl+C\n");
    if (contador == 3) {
        instala_handler(SIGINT, SIG_DFL, -1, 0);
        kill(getpid(), SIGINT);
    }
}

int main(int argc, char *argv[]) {
    bool automatico = argc > 1 && strcmp(argv[1], "auto") == 0;
    instala_handler(SIGINT, handler_sigint, -1, 0);
    printf("Meu pid: %d\n", getpid());
    fflush(stdout);
    for (int i = 0;; i++) {
        if (automatico && i < 3) {
            sleep(1);
            raise(SIGINT);
        } else {
            pause();
        }
    }
    return 0;
}
