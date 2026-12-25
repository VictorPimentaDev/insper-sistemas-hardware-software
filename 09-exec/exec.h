#ifndef SHS_EXEC_H
#define SHS_EXEC_H

#include <stdbool.h>

/*
 * Aula 12 - Carregamento de programas: argc/argv, execvp, fork + exec + wait.
 */

/* Aula 12: soma os argumentos argv[1..argc-1]; texto que nao e numero vale 0.
 * Retorna false (e nao altera *soma) se houver menos de 2 argumentos. */
bool soma_argumentos(int argc, char *const argv[], double *soma);

/* Aula 12, eh_par: 1 se n e par, 0 se e impar, -1 se e negativo. */
int eh_par(long n);

/* Executa 'caminho' com 'args' (args[0] = nome, terminado em NULL) em um filho
 * via fork + execvp e espera. Devolve em *codigo o valor de retorno do programa
 * ja convertido para char (assim 255 vira -1), ou -2 se o filho morreu por sinal.
 * Retorna 0 em sucesso. */
int executa_e_espera(const char *caminho, char *const args[], int *codigo);

/* Aula 12: para cada numero, roda eh_par em um filho e usa o retorno.
 * Para no primeiro numero negativo (eh_par retorna -1).
 * resultados recebe 1 (par) ou 0 (impar). Retorna quantos foram classificados. */
int classifica_pares(const char *eh_par_bin, const long *numeros, int n, int *resultados);

/* Simulado AF, questao 2 (SisCoin): repete fork + exec do programa ate ele
 * retornar 0 (sucesso). Para tambem se retornar -1 (valor negativo ou parametros
 * incorretos). *tentativas recebe quantas execucoes foram feitas.
 * Retorna o ultimo codigo (0 ou -1), ou -3 se passar de max_tentativas. */
int repete_ate_sucesso(const char *programa, char *const args[], int max_tentativas,
                       int *tentativas, int *ultimo_codigo);

#endif
