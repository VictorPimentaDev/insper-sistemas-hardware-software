#ifndef SHS_DOWNLOADER_H
#define SHS_DOWNLOADER_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Lab02 - Processos e Bibliotecas: web_downloader.
 * Arquivos sempre com open/read/write/close (POSIX). Download com libcurl.
 */

/* "http://exemplo.com/pagina.html" -> "exemplo_com_pagina.html":
 * remove http:// ou https:// e troca barras e pontos (menos o ultimo ponto) por '_'. */
void nome_arquivo_de_url(const char *url, char *saida, size_t tam);

/* Le um arquivo com uma URL por linha. Devolve um vetor de strings (terminado
 * em NULL) alocado no heap, ou NULL em erro. Libere com libera_urls. */
char **le_lista_urls(const char *caminho, int *quantidade);
void libera_urls(char **urls);

/* Baixa url para arquivo. Retorna true em sucesso; em falha nao deixa arquivo. */
bool baixa_url(const char *url, const char *arquivo);

#endif
