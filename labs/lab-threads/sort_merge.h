#ifndef SHS_SORT_MERGE_H
#define SHS_SORT_MERGE_H

#include <stdbool.h>

/*
 * Lab03 - Threads: Sort-Merge externo paralelo.
 * Entrada: um inteiro por linha. Todo acesso a arquivos usa open/read/write/close
 * (ou pread/pwrite); nada de stdio para arquivos e nenhuma variavel global.
 */

/* Le todos os inteiros de um arquivo texto (um por linha) para um vetor alocado.
 * Devolve o vetor (o chamador da free) e grava a quantidade em *n; NULL em erro. */
long *le_inteiros(const char *caminho, long *n);

/* Escreve n inteiros, um por linha. */
bool escreve_inteiros(const char *caminho, const long *v, long n);

/* Fase Sort: divide o arquivo em nthreads blocos de linhas; cada thread le seu
 * bloco, ordena e grava sort_<i>.txt no diretorio dir.
 * tamanhos[i] recebe quantos itens a thread i ordenou. */
int fase_sort(const char *entrada, int nthreads, const char *dir, long *tamanhos);

/* Fase Merge: intercala pares de arquivos ordenados ate sobrar um.
 * Os arquivos gerados seguem a regra do lab: "<threads simultaneas><indice>.txt"
 * (ex.: 2 threads -> 20.txt e 21.txt; depois 1 thread -> 10.txt).
 * Devolve o caminho do arquivo final (dentro de dir) em 'final'. */
int fase_merge(int nthreads, const char *dir, char *final, int tam_final);

/* Verifica se o arquivo esta em ordem nao decrescente e tem n itens. */
bool esta_ordenado(const char *caminho, long n);

#endif
