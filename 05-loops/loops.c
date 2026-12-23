#include "loops.h"

/*
 * 07-loops/ex1 (<soma_2n>):
 *   movl $1, %eax ; jmp Lcond
 *   Lbody: shrl %edi ; addl $1, %eax
 *   Lcond: cmpl $1, %edi ; ja Lbody
 *   ret
 * Nota: shrl e ja sao UNSIGNED!
 */
int soma_2n(unsigned int n) {
    int count = 1;
    while (n > 1U) {
        n >>= 1U;
        count++;
    }
    return count;
}

/*
 * 07-loops/exslide (<funcao>):
 *   movl %edi, %eax ; movl $0, %edx ; jmp Lcond
 *   Lbody: addl %edi, %edx ; addl $1, %eax
 *   Lcond: cmpl %esi, %eax ; jle Lbody
 *   movl %edx, %eax ; ret
 */
int funcao_slide(int a, int b) {
    int acc = 0;
    for (int i = a; i <= b; i++) {
        acc += a;
    }
    return acc;
}

long soma_faixa(int inicio, int fim) {
    long total = 0;
    for (int i = inicio; i <= fim; i++) {
        total += i;
    }
    return total;
}

uint64_t fatorial_iter(unsigned int n) {
    uint64_t r = 1;
    for (unsigned int i = 2; i <= n; i++) {
        r *= i;
    }
    return r;
}

unsigned int mdc_euclides(unsigned int a, unsigned int b) {
    while (b != 0U) {
        unsigned int r = a % b;
        a = b;
        b = r;
    }
    return a;
}
