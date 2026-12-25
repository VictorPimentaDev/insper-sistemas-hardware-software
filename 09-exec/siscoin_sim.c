#include <stdio.h>
#include <stdlib.h>

/* Simulacao do executavel ./siscoin do simulado da AF (questao 2).
 * Uso: siscoin <origem> <destino> <valor> [arquivo_de_estado]
 * Retorna -1 se o valor for negativo ou faltarem parametros,
 *          0 se a transferencia deu certo,
 *          1..4 em falha de rede.
 * Sem rede de verdade: as duas primeiras tentativas falham e a terceira funciona. */
int main(int argc, char *argv[]) {
    if (argc < 4 || argc > 5) {
        return -1;
    }
    if (atof(argv[3]) < 0) {
        return -1;
    }
    const char *estado = argc == 5 ? argv[4] : NULL;
    int tentativa = 0;
    if (estado != NULL) {
        FILE *f = fopen(estado, "r");
        if (f != NULL) {
            if (fscanf(f, "%d", &tentativa) != 1) {
                tentativa = 0;
            }
            fclose(f);
        }
        f = fopen(estado, "w");
        if (f != NULL) {
            fprintf(f, "%d\n", tentativa + 1);
            fclose(f);
        }
    }
    if (tentativa < 2) {
        return 1 + tentativa; /* 1..4 */
    }
    return 0;
}
