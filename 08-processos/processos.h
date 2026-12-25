#ifndef SHS_PROCESSOS_H
#define SHS_PROCESSOS_H

#include <stdbool.h>
#include <sys/types.h>

/*
 * Aula 11 - Processos: fork, getpid/getppid, wait/waitpid e arvores de processos.
 * Todas as funcoes que criam filhos esperam por eles antes de retornar, entao o
 * processo chamador nunca deixa filhos zumbis.
 */

/* Resultado de esperar um filho: pid retornado por wait e o wstatus bruto. */
typedef struct {
    pid_t pid;
    int wstatus;
} fim_filho_t;

/* Aula 11, exemplo1-fork: o filho multiplica 'inicial' por 2; como a memoria e
 * copiada, o pai continua vendo 'inicial'. Devolve os dois valores observados. */
int fork_isolamento(int inicial, int *valor_pai, int *valor_filho);

/* Aula 11: cria n filhos (ids 1..n). ids_observados[0] recebe 0 (o pai) e
 * ids_observados[k] recebe o id que o k-esimo filho enxergou.
 * Retorna o numero de processos que executaram o "corpo" (deve ser n + 1). */
int cria_n_filhos(int n, int *ids_observados);

/* Aula 11, exemplo2-certo: o filho dorme e retorna 'codigo'; o pai espera com wait. */
int espera_filho_com_codigo(int codigo, fim_filho_t *fim);

/* Exercicio extra: dois filhos calculam o dobro e a metade de x.
 * dobro_eh_filho/metade_eh_filho indicam se quem calculou era mesmo um filho. */
int dobro_e_metade(long x, long *dobro, double *metade, bool *dobro_eh_filho, bool *metade_eh_filho);

/* Exercicio extra: 4 filhos calculam em paralelo n1-n2, n1+n2, n1/n2 e n1*n2.
 * resultados[0..3] recebem os quatro valores nessa ordem. n2 deve ser != 0. */
int quatro_operacoes(long n1, long n2, long resultados[4]);

/* Exercicio extra: arvore P1 -> (P2, P3) e P3 -> (P4, P5).
 * pais[i] recebe o indice (1..5) do processo que criou P(i+1); pais[0] = 0.
 * Retorna o numero de processos da arvore (5) ou -1 em erro. */
int arvore_processos(int pais[5]);

/* Exercicio extra: cria n filhos do mesmo pai; cada um informa sua ordem (1..n).
 * O pai espera todos com waitpid e guarda os codigos de saida em codigos[0..n-1]. */
int filhos_do_mesmo_pai(int n, int *ordens, int *codigos);

/* Exercicio extra: conta em paralelo (com 'filhos' processos) quantos elementos
 * de a[0..n-1] sao menores que c. por_filho[i] recebe a contagem parcial do filho i.
 * Retorna o total, ou -1 se n nao for multiplo de filhos. */
int conta_menores_paralelo(const int *a, int n, int c, int filhos, int *por_filho);

/* waitpid nao bloqueante (WNOHANG) em um filho que ainda nao terminou: deve dar 0. */
int checa_filho_ainda_rodando(int *retorno_wnohang);

#endif
