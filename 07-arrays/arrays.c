#include "arrays.h"

/*
 * 09-arrays/ex1.o (<soma>):
 *   movl $0, %edx ; movl $0, %eax ; jmp Lcond
 *   Lbody: movslq %edx, %rcx ; addl (%rdi,%rcx,4), %eax ; addl $1, %edx
 *   Lcond: cmpl %esi, %edx ; jl Lbody
 */
int arr_soma(const int *v, int n) {
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += v[i];
    }
    return total;
}

/*
 * 09-arrays/ex2.o (<func_que_recebe_array>):
 *   movl 0x4(%rdi), %eax
 *   addl (%rdi), %eax
 *   cmpl 0x8(%rdi), %eax
 *   setl %al ; movzbl %al, %eax ; ret
 */
int arr_soma_menor_terceiro(const int *v) {
    return (v[0] + v[1]) < v[2];
}

/*
 * 09-arrays/ex3.o (<first_neg>):
 *   percorre i de 0 ate n-1; para no primeiro v[i] < 0 (cmpl $0, ... ; js).
 *   Se nenhum for negativo, retorna n (ou 0 se n <= 0).
 */
int arr_first_neg(const int *v, int n) {
    int i = 0;
    while (i < n) {
        if (v[i] < 0) {
            return i;
        }
        i++;
    }
    return i;
}

/* 10-revisao-AI/ex2.c: func1 */
void rev_preenche_u16(unsigned short *vec) {
    vec[0] = 0;
    vec[1] = 10;
    vec[2] = 20;
}

/* 10-revisao-AI/ex2.c: func2 */
void rev_preenche_mult10(int *vec, int n) {
    for (int i = 0; i < n; i++) {
        vec[i] = i * 10;
    }
}

/* 10-revisao-AI/ex4.c: ex4 */
int rev_soma_multiplos4(unsigned short n) {
    int res = 0;
    int i = 1;
    while (i < (int)n) {
        res += i * 4;
        i++;
    }
    return res;
}
