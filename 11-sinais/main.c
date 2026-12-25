#include "sinais.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    status_filho_t st;
    filho_termina_normal(2, &st);
    printf("filho que fez exit(2): WIFEXITED=%d WEXITSTATUS=%d WIFSIGNALED=%d\n",
           st.saiu_normalmente, st.codigo_saida, st.morto_por_sinal);

    filho_termina_por_sinal(SIGKILL, &st);
    printf("filho morto com kill(SIGKILL): WIFEXITED=%d WIFSIGNALED=%d WTERMSIG=%d (%s)\n",
           st.saiu_normalmente, st.morto_por_sinal, st.sinal, strsignal(st.sinal));

    filho_termina_por_sinal(SIGINT, &st);
    printf("filho morto com kill(SIGINT):  WIFEXITED=%d WIFSIGNALED=%d WTERMSIG=%d (%s)\n",
           st.saiu_normalmente, st.morto_por_sinal, st.sinal, strsignal(st.sinal));

    char log[8];
    sinais_aninhados(false, log);
    printf("SIGUSR2 enviado dentro do handler de SIGUSR1, sem bloqueio: ordem = %s\n", log);
    sinais_aninhados(true, log);
    printf("mesmo experimento com SIGUSR2 na sa_mask do handler:       ordem = %s\n", log);
    return 0;
}
