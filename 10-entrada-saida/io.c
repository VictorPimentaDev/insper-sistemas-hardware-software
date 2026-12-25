#include "io.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static ssize_t le_retry(int fd, void *buf, size_t n) {
    ssize_t r;
    do {
        r = read(fd, buf, n);
    } while (r < 0 && errno == EINTR);
    return r;
}

static bool escreve_tudo(int fd, const void *buf, size_t n) {
    const unsigned char *p = buf;
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR) {
            continue;
        }
        if (w <= 0) {
            return false;
        }
        p += w;
        n -= (size_t)w;
    }
    return true;
}

static pid_t espera(pid_t pid, int *ws) {
    pid_t r;
    do {
        r = waitpid(pid, ws, 0);
    } while (r < 0 && errno == EINTR);
    return r;
}

long copia_arquivo(const char *origem, const char *destino, size_t tam_buffer, bool sobrescrever) {
    if (tam_buffer == 0) {
        tam_buffer = 1;
    }
    int fd_in = open(origem, O_RDONLY);
    if (fd_in < 0) {
        return COPIA_ERRO_ORIGEM;
    }
    int flags = O_WRONLY | O_CREAT | (sobrescrever ? O_TRUNC : O_EXCL);
    int fd_out = open(destino, flags, 0640);
    if (fd_out < 0) {
        int e = errno;
        close(fd_in);
        return e == EEXIST ? COPIA_DESTINO_EXISTE : COPIA_ERRO_DESTINO;
    }
    unsigned char *buf = malloc(tam_buffer);
    if (buf == NULL) {
        close(fd_in);
        close(fd_out);
        return COPIA_ERRO_ESCRITA;
    }
    long total = 0;
    long resultado = 0;
    for (;;) {
        ssize_t r = le_retry(fd_in, buf, tam_buffer);
        if (r == 0) {
            break; /* fim do arquivo */
        }
        if (r < 0) {
            resultado = COPIA_ERRO_ORIGEM;
            break;
        }
        if (!escreve_tudo(fd_out, buf, (size_t)r)) {
            resultado = COPIA_ERRO_ESCRITA;
            break;
        }
        total += r;
    }
    free(buf);
    close(fd_in);
    if (close(fd_out) < 0 && resultado == 0) {
        resultado = COPIA_ERRO_ESCRITA;
    }
    return resultado != 0 ? resultado : total;
}

char *proxima_linha(int fd) {
    size_t cap = 128;
    size_t tam = 0;
    char *linha = malloc(cap);
    if (linha == NULL) {
        return NULL;
    }
    for (;;) {
        char ch;
        ssize_t r = le_retry(fd, &ch, 1);
        if (r <= 0) {
            break; /* EOF (ou erro): devolve o que ja foi lido, se houver */
        }
        if (tam + 2 > cap) {
            size_t novo_cap = cap * 2;
            char *novo = realloc(linha, novo_cap);
            if (novo == NULL) {
                free(linha);
                return NULL;
            }
            linha = novo;
            cap = novo_cap;
        }
        linha[tam++] = ch;
        if (ch == '\n') {
            break;
        }
    }
    if (tam == 0) {
        free(linha);
        return NULL;
    }
    linha[tam] = '\0';
    return linha;
}

int filtra_linhas_maiusculas(const char *entrada, const char *saida) {
    int fd_in = open(entrada, O_RDONLY);
    if (fd_in < 0) {
        return -1;
    }
    int fd_out = open(saida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd_out < 0) {
        close(fd_in);
        return -1;
    }
    int escritas = 0;
    char *linha;
    while ((linha = proxima_linha(fd_in)) != NULL) {
        if (linha[0] >= 'A' && linha[0] <= 'Z') {
            if (!escreve_tudo(fd_out, linha, strlen(linha))) {
                free(linha);
                escritas = -1;
                break;
            }
            escritas++;
        }
        free(linha);
    }
    close(fd_in);
    close(fd_out);
    return escritas;
}

int pipe_ida_e_volta(const char *msg, char *resposta, size_t tam_resposta) {
    int ida[2], volta[2];
    if (pipe(ida) != 0) {
        return -1;
    }
    if (pipe(volta) != 0) {
        close(ida[0]);
        close(ida[1]);
        return -1;
    }
    size_t n = strlen(msg);
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        close(ida[1]);
        close(volta[0]);
        char *buf = malloc(n + 1);
        size_t lidos = 0;
        if (buf != NULL) {
            while (lidos < n) {
                ssize_t r = le_retry(ida[0], buf + lidos, n - lidos);
                if (r <= 0) {
                    break;
                }
                lidos += (size_t)r;
            }
            for (size_t i = 0; i < lidos / 2; i++) {
                char t = buf[i];
                buf[i] = buf[lidos - 1 - i];
                buf[lidos - 1 - i] = t;
            }
            escreve_tudo(volta[1], buf, lidos);
            free(buf);
        }
        close(ida[0]);
        close(volta[1]);
        _exit(0);
    }
    close(ida[0]);
    close(volta[1]);
    bool ok = escreve_tudo(ida[1], msg, n);
    close(ida[1]); /* EOF para o filho */
    size_t lidos = 0;
    while (lidos + 1 < tam_resposta) {
        ssize_t r = le_retry(volta[0], resposta + lidos, tam_resposta - 1 - lidos);
        if (r <= 0) {
            break;
        }
        lidos += (size_t)r;
    }
    resposta[lidos] = '\0';
    close(volta[0]);
    espera(filho, NULL);
    return ok ? (int)lidos : -1;
}

int escreve_redirecionando_stdout(const char *arquivo, const char *texto) {
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        int fd = open(arquivo, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            _exit(1);
        }
        if (dup2(fd, STDOUT_FILENO) < 0) {
            _exit(1);
        }
        close(fd); /* o fd 1 continua apontando para o arquivo */
        bool ok = escreve_tudo(STDOUT_FILENO, texto, strlen(texto));
        _exit(ok ? 0 : 1);
    }
    int ws = 0;
    espera(filho, &ws);
    return WIFEXITED(ws) && WEXITSTATUS(ws) == 0 ? 0 : -1;
}

int pipeline_dois_programas(char *const args_a[], char *const args_b[], const char *saida) {
    int p[2];
    if (pipe(p) != 0) {
        return -1;
    }
    pid_t a = fork();
    if (a < 0) {
        return -1;
    }
    if (a == 0) {
        close(p[0]);
        dup2(p[1], STDOUT_FILENO);
        close(p[1]);
        execvp(args_a[0], args_a);
        _exit(127);
    }
    pid_t b = fork();
    if (b < 0) {
        return -1;
    }
    if (b == 0) {
        close(p[1]);
        dup2(p[0], STDIN_FILENO);
        close(p[0]);
        int fd = open(saida, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            _exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
        execvp(args_b[0], args_b);
        _exit(127);
    }
    /* o pai nao usa o pipe; se nao fechar, B nunca ve EOF */
    close(p[0]);
    close(p[1]);
    int ws_a = 0, ws_b = 0;
    espera(a, &ws_a);
    espera(b, &ws_b);
    bool ok = WIFEXITED(ws_a) && WEXITSTATUS(ws_a) == 0 && WIFEXITED(ws_b) && WEXITSTATUS(ws_b) == 0;
    return ok ? 0 : -1;
}

int permissoes_de(const char *caminho) {
    struct stat st;
    if (stat(caminho, &st) != 0) {
        return -1;
    }
    return (int)(st.st_mode & 0777);
}
