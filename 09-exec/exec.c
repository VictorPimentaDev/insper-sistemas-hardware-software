#include "exec.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

bool soma_argumentos(int argc, char *const argv[], double *soma) {
    if (argc < 3) {
        return false;
    }
    double total = 0.0;
    for (int i = 1; i < argc; i++) {
        total += atof(argv[i]); /* atof devolve 0.0 quando nao ha numero */
    }
    *soma = total;
    return true;
}

int eh_par(long n) {
    if (n < 0) {
        return -1;
    }
    return n % 2 == 0 ? 1 : 0;
}

int executa_e_espera(const char *caminho, char *const args[], int *codigo) {
    pid_t filho = fork();
    if (filho < 0) {
        return -1;
    }
    if (filho == 0) {
        execvp(caminho, args);
        /* so chega aqui se o exec falhou */
        _exit(127);
    }
    int ws = 0;
    pid_t r;
    do {
        r = waitpid(filho, &ws, 0);
    } while (r < 0);
    if (r != filho) {
        return -1;
    }
    if (WIFEXITED(ws)) {
        *codigo = (char)WEXITSTATUS(ws);
    } else {
        *codigo = -2;
    }
    return 0;
}

int classifica_pares(const char *eh_par_bin, const long *numeros, int n, int *resultados) {
    int classificados = 0;
    for (int i = 0; i < n; i++) {
        char texto[32];
        snprintf(texto, sizeof(texto), "%ld", numeros[i]);
        char *args[] = {(char *)eh_par_bin, texto, NULL};
        int codigo = 0;
        if (executa_e_espera(eh_par_bin, args, &codigo) != 0) {
            return -1;
        }
        if (codigo == -1) {
            break;
        }
        resultados[classificados++] = codigo;
    }
    return classificados;
}

int repete_ate_sucesso(const char *programa, char *const args[], int max_tentativas,
                       int *tentativas, int *ultimo_codigo) {
    int feitas = 0;
    int ret = 0;
    do {
        if (feitas >= max_tentativas) {
            *tentativas = feitas;
            *ultimo_codigo = ret;
            return -3;
        }
        if (executa_e_espera(programa, args, &ret) != 0) {
            return -1;
        }
        feitas++;
    } while (ret > 0);
    *tentativas = feitas;
    *ultimo_codigo = ret;
    return ret;
}
