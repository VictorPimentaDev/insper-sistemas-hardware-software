#ifndef SHS_SINAIS_H
#define SHS_SINAIS_H

#include <signal.h>
#include <stdbool.h>
#include <sys/types.h>

/*
 * Aulas 14 e 15 - Sinais: status de wait, kill, sigaction, bloqueio com sa_mask,
 * sinais que interrompem sleep/read (EINTR) e o padrao "handler so marca flag".
 */

typedef struct {
    pid_t pid;
    bool saiu_normalmente;   /* WIFEXITED  */
    int codigo_saida;        /* WEXITSTATUS */
    bool morto_por_sinal;    /* WIFSIGNALED */
    int sinal;               /* WTERMSIG */
} status_filho_t;

/* Aula 14: cria um filho que termina com exit(codigo) e descreve o status. */
int filho_termina_normal(int codigo, status_filho_t *st);

/* Aula 14: cria um filho em laco, envia 'sinal' com kill e descreve o status. */
int filho_termina_por_sinal(int sinal, status_filho_t *st);

/* Aula 15: sleep que continua dormindo o tempo restante quando e interrompido
 * por um sinal (sleep devolve quanto faltava). Devolve o total dormido. */
unsigned int dorme_completo(unsigned int segundos);

/* Contadores atualizados pelos handlers (volatile sig_atomic_t). */
extern volatile sig_atomic_t contador_sigusr1;
extern volatile sig_atomic_t contador_sigusr2;

/* Instala um handler com sigaction. Se bloquear >= 0, esse sinal entra na
 * sa_mask e fica bloqueado enquanto o handler roda. */
int instala_handler(int sinal, void (*handler)(int), int bloquear, int flags);

void handler_conta_sigusr1(int sinal);
void handler_conta_sigusr2(int sinal);

/* Aula 15 (sinais concorrentes): dispara SIGUSR1 para o proprio processo; dentro
 * do handler de SIGUSR1, dispara SIGUSR2. Se 'bloquear' for true, SIGUSR2 fica
 * na sa_mask do handler de SIGUSR1 e so e entregue depois que ele termina.
 * log recebe a ordem dos eventos: '1' entrada USR1, '2' entrada USR2,
 * 'a' saida USR1, 'b' saida USR2. */
int sinais_aninhados(bool bloquear, char log[8]);

/* Simulado AF, questao 3: salva 'valor' em formato texto usando apenas
 * open/write/close. Retorna 0 em sucesso. */
int salva_pi(const char *caminho, double valor);

#endif
