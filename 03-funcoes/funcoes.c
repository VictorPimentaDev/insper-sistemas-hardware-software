#include "funcoes.h"

int aula03_funcao1(int a, const int *b) {
    int b1 = *b;
    return b1 + a;
}

int aula03_funcao2(int a, int *times_called) {
    (*times_called)++;
    return (*times_called) + a;
}

/*
 * 04-funcoes-mov/ex1.o:
 *   movl %edi, %eax
 *   subl %esi, %eax
 *   retq
 */
int fn_ex1(int a, int b) {
    return a - b;
}

/*
 * 04-funcoes-mov/ex2.o:
 *   addl $0xa, %edi
 *   movl %edi, (%rsi)
 *   retq
 */
void fn_ex2(int a, int *b) {
    *b = a + 10;
}

/*
 * 04-funcoes-mov/ex3.o:
 *   movl (%rsi), %eax
 *   imull %eax, %eax
 *   movl %eax, (%rdi)
 *   retq
 */
void fn_ex3(int *dst, const int *src) {
    int v = *src;
    *dst = v * v;
}

/*
 * 04-funcoes-mov/ex4:
 *   imull %esi, %edi
 *   leal  0x20(%rdi), %eax
 *   retq
 */
int fn_ex4(int a, int b) {
    return a * b + 32;
}

/*
 * 04-funcoes-mov/ex5:
 *   movl %edi, %eax
 *   movq %rdx, %rdi
 *   cltd
 *   idivl %esi
 *   movl %eax, (%rdi)
 *   movl %edx, (%rcx)
 *   retq
 */
void fn_ex5(int a, int b, int *quociente, int *resto) {
    *quociente = a / b;
    *resto = a % b;
}
