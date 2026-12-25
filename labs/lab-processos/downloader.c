#define _DARWIN_C_SOURCE
#include "downloader.h"

#include <curl/curl.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void nome_arquivo_de_url(const char *url, char *saida, size_t tam) {
    if (strncmp(url, "https://", 8) == 0) {
        url += 8;
    } else if (strncmp(url, "http://", 7) == 0) {
        url += 7;
    }
    size_t n = strlen(url);
    if (n >= tam) {
        n = tam - 1;
    }
    memcpy(saida, url, n);
    saida[n] = '\0';
    const char *ultimo_ponto = strrchr(saida, '.');
    for (size_t i = 0; i < n; i++) {
        if (saida[i] == '/' || (saida[i] == '.' && &saida[i] != ultimo_ponto)) {
            saida[i] = '_';
        }
    }
}

static bool escreve_tudo(int fd, const char *buf, size_t n) {
    while (n > 0) {
        ssize_t w = write(fd, buf, n);
        if (w < 0 && errno == EINTR) {
            continue;
        }
        if (w <= 0) {
            return false;
        }
        buf += w;
        n -= (size_t)w;
    }
    return true;
}

char **le_lista_urls(const char *caminho, int *quantidade) {
    int fd = open(caminho, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }
    size_t cap = 4096, tam = 0;
    char *dados = malloc(cap);
    if (dados == NULL) {
        close(fd);
        return NULL;
    }
    for (;;) {
        if (tam + 1 >= cap) {
            cap *= 2;
            char *novo = realloc(dados, cap);
            if (novo == NULL) {
                free(dados);
                close(fd);
                return NULL;
            }
            dados = novo;
        }
        ssize_t r = read(fd, dados + tam, cap - tam - 1);
        if (r < 0 && errno == EINTR) {
            continue;
        }
        if (r <= 0) {
            break;
        }
        tam += (size_t)r;
    }
    close(fd);
    dados[tam] = '\0';

    int n = 0;
    int capacidade = 8;
    char **urls = malloc(sizeof(char *) * (size_t)capacidade);
    char *salvar = NULL;
    for (char *linha = strtok_r(dados, "\r\n", &salvar); linha != NULL;
         linha = strtok_r(NULL, "\r\n", &salvar)) {
        if (linha[0] == '\0') {
            continue;
        }
        if (n + 2 > capacidade) {
            capacidade *= 2;
            char **novo = realloc(urls, sizeof(char *) * (size_t)capacidade);
            if (novo == NULL) {
                break;
            }
            urls = novo;
        }
        urls[n++] = strdup(linha);
    }
    urls[n] = NULL;
    free(dados);
    *quantidade = n;
    return urls;
}

void libera_urls(char **urls) {
    if (urls == NULL) {
        return;
    }
    for (int i = 0; urls[i] != NULL; i++) {
        free(urls[i]);
    }
    free(urls);
}

/* callback do libcurl: grava no descritor POSIX passado em userdata */
static size_t grava_em_fd(char *ptr, size_t size, size_t nmemb, void *userdata) {
    int fd = *(int *)userdata;
    size_t total = size * nmemb;
    return escreve_tudo(fd, ptr, total) ? total : 0;
}

bool baixa_url(const char *url, const char *arquivo) {
    int fd = open(arquivo, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        return false;
    }
    CURL *curl = curl_easy_init();
    bool ok = false;
    if (curl != NULL) {
        curl_easy_setopt(curl, CURLOPT_URL, url);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, grava_em_fd);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &fd);
        curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "web_downloader-shs/1.0");
        ok = curl_easy_perform(curl) == CURLE_OK;
        curl_easy_cleanup(curl);
    }
    close(fd);
    if (!ok) {
        unlink(arquivo);
    }
    return ok;
}
