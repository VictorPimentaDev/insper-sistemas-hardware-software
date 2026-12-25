#ifndef SHS_IO_H
#define SHS_IO_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

/*
 * Aula 13 - Entrada/Saida POSIX: open, read, write, close, permissoes,
 * pipes e redirecionamento com dup2. Revisao (Aula 20, parte 3): proxima_linha.
 */

typedef enum {
    COPIA_OK = 0,
    COPIA_ERRO_ORIGEM = -1,
    COPIA_ERRO_DESTINO = -2,
    COPIA_DESTINO_EXISTE = -3, /* destino existe e foi pedido para nao sobrescrever */
    COPIA_ERRO_ESCRITA = -4
} resultado_copia_t;

/* copy_file da Aula 13 com buffer de 'tam_buffer' bytes.
 * Se sobrescrever for false, usa O_EXCL e devolve COPIA_DESTINO_EXISTE se o
 * destino ja existir. Em sucesso devolve o numero de bytes copiados (>= 0). */
long copia_arquivo(const char *origem, const char *destino, size_t tam_buffer, bool sobrescrever);

/* Revisao Aula 20: le a proxima linha do descritor fd, byte a byte, sem getline.
 * Linhas de tamanho arbitrario (realoca). Devolve a linha incluindo o '\n'
 * (exceto se o arquivo terminar sem '\n'), ou NULL no fim do arquivo.
 * O chamador deve dar free() no resultado. */
char *proxima_linha(int fd);

/* Revisao Aula 20, parte 3: copia para 'saida' as linhas de 'entrada' que
 * comecam com letra maiuscula. Retorna quantas linhas foram escritas, ou -1. */
int filtra_linhas_maiusculas(const char *entrada, const char *saida);

/* Pipe anonimo: o pai escreve 'msg', o filho le e devolve o texto invertido
 * por um segundo pipe. 'resposta' precisa caber strlen(msg) + 1 bytes. */
int pipe_ida_e_volta(const char *msg, char *resposta, size_t tam_resposta);

/* Redirecionamento: em um filho, faz dup2 do arquivo sobre stdout (fd 1),
 * escreve 'texto' com write e termina. O stdout do pai nao muda. */
int escreve_redirecionando_stdout(const char *arquivo, const char *texto);

/* Pipeline "cmd1 | cmd2" montado a mao: filho A roda prog_a com stdout no pipe,
 * filho B roda prog_b com stdin vindo do pipe. A saida de B vai para 'saida'. */
int pipeline_dois_programas(char *const args_a[], char *const args_b[], const char *saida);

/* Permissoes: devolve os bits de permissao (ex.: 0640) do arquivo, ou -1. */
int permissoes_de(const char *caminho);

#endif
