#include "locais.h"

/*
 * 08-variaveis-locais/ex2 (<func2>):
 *   addl $1, (%rdi)
 *   retq
 */
void locais_func2(int *p) {
    (*p) += 1;
}

/*
 * 08-variaveis-locais/ex2 (<func1>):
 *   subq $0x10, %rsp
 *   movl $0xa, 0xc(%rsp)   ; a = 10
 *   movl $0xb, 0x8(%rsp)   ; b = 11
 *   leaq 0xc(%rsp), %rdi ; call func2  ; a -> 11
 *   addl $1, 0x8(%rsp)     ; b -> 12
 *   leaq 0x8(%rsp), %rdi ; call func2  ; b -> 13
 */
void locais_func1(int *out_a, int *out_b) {
    int a = 10;
    int b = 11;
    locais_func2(&a);
    b += 1;
    locais_func2(&b);
    if (out_a) *out_a = a;
    if (out_b) *out_b = b;
}

/*
 * 08-variaveis-locais/ex3 (<main>):
 *   scanf("%d", &x);
 *   cmpl $0, 0xc(%rsp) ; js Lneg -> puts("Negativo") else puts("Positivo!")
 * Nota: js testa SF=1 (x < 0), logo x == 0 cai em "Positivo!".
 */
const char *classifica_sinal(int x) {
    if (x < 0) {
        return "Negativo";
    }
    return "Positivo!";
}

static void troca_int(int *x, int *y) {
    int tmp = *x;
    *x = *y;
    *y = tmp;
}

void ordena3(int *a, int *b, int *c) {
    if (*a > *b) troca_int(a, b);
    if (*b > *c) troca_int(b, c);
    if (*a > *b) troca_int(a, b);
}
