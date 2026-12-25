#include "io.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void mostra_arquivo(const char *caminho) {
    int fd = open(caminho, O_RDONLY);
    char *linha;
    while ((linha = proxima_linha(fd)) != NULL) {
        fputs(linha, stdout);
        free(linha);
    }
    close(fd);
}

int main(void) {
    const char *dir = "/tmp/shs_io_demo";
    char origem[256], destino[256], filtrado[256], redir[256], pipearq[256], entrada[256];
    char cmd[300];
    snprintf(cmd, sizeof(cmd), "rm -rf %s && mkdir -p %s", dir, dir);
    if (system(cmd) != 0) {
        return 1;
    }
    snprintf(origem, sizeof(origem), "%s/origem.txt", dir);
    snprintf(destino, sizeof(destino), "%s/destino.txt", dir);
    snprintf(filtrado, sizeof(filtrado), "%s/maiusculas.txt", dir);
    snprintf(redir, sizeof(redir), "%s/redir.txt", dir);
    snprintf(pipearq, sizeof(pipearq), "%s/pipeline.txt", dir);
    snprintf(entrada, sizeof(entrada), "%s/linhas.txt", dir);

    const char *texto = "banana\nAbacaxi\ncarro\nZebra\nultima linha sem quebra";
    int fd = open(entrada, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    write(fd, texto, strlen(texto));
    close(fd);
    fd = open(origem, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    write(fd, texto, strlen(texto));
    close(fd);

    long bytes = copia_arquivo(origem, destino, 100, true);
    printf("copia_arquivo(origem -> destino, buffer 100): %ld bytes\n", bytes);
    printf("permissoes de destino.txt: %04o\n", permissoes_de(destino));
    long r = copia_arquivo(origem, destino, 100, false);
    printf("copia sem sobrescrever em destino existente: %s\n",
           r == COPIA_DESTINO_EXISTE ? "COPIA_DESTINO_EXISTE" : "outro resultado");

    printf("proxima_linha + filtro de maiusculas:\n");
    int n = filtra_linhas_maiusculas(entrada, filtrado);
    printf("  %d linhas comecam com maiuscula:\n", n);
    mostra_arquivo(filtrado);

    char resposta[64];
    pipe_ida_e_volta("processos e pipes", resposta, sizeof(resposta));
    printf("pipe ida e volta: \"processos e pipes\" -> \"%s\"\n", resposta);

    escreve_redirecionando_stdout(redir, "escrito pelo filho com stdout redirecionado via dup2\n");
    printf("dup2: conteudo de redir.txt = ");
    mostra_arquivo(redir);

    char *a[] = {"printf", "pera\\nbanana\\nabacaxi\\nbanana\\n", NULL};
    char *b[] = {"sort", NULL};
    pipeline_dois_programas(a, b, pipearq);
    printf("pipeline printf | sort (saida em arquivo):\n");
    mostra_arquivo(pipearq);
    return 0;
}
