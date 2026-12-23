#include "condicionais.h"

/*
 * 05-condicionais/ex1.o:
 *   cmpl $0xa, %edi ; setg %al ; movzbl %al, %eax
 */
int cond_ex1(int a) {
    return a > 10;
}

/*
 * 05-condicionais/ex2.o:
 *   cmpq %rsi, %rdi ; setbe %al ; movzbl %al, %eax
 * Nota: setbe e comparacao SEM SINAL (below or equal -> unsigned <=).
 */
int cond_ex2(unsigned long a, unsigned long b) {
    return a <= b;
}

/*
 * 05-condicionais/ex3.o:
 *   cmpq %rsi, %rdi ; setg %al
 *   testq %rsi, %rsi ; setg %dl
 *   andl %edx, %eax ; movzbl %al, %eax
 */
int cond_ex3(long a, long b) {
    return (a > b) && (b > 0);
}

/*
 * 05-condicionais/ex4.o (<fun4>):
 *   testq %rdi, %rdi ; jle L1
 *   movl $2, %eax ; Lmul: imulq %rsi, %rax ; ret
 *   L1: movl $1, %eax ; jmp Lmul
 */
long cond_fun4(long a, long b) {
    return (a > 0 ? 2L : 1L) * b;
}

/*
 * 05-condicionais/ex5.o:
 *   (a > 0 && b <= 0) ? (a + 5) : (b - 2)
 */
long cond_ex5(long a, long b) {
    if (a > 0 && b <= 0) {
        return a + 5;
    }
    return b - 2;
}

/*
 * 05-condicionais/ex6.o:
 *   cmpq %rsi, %rdi ; jle L1 ; movq %rdi, %rsi
 *   L1: testq %rdi, %rdi ; jle L2 ; negq %rsi
 *   L2: movl %esi, %eax ; ret
 */
int cond_ex6(long a, long b) {
    long r = (a > b) ? a : b;
    if (a > 0) {
        r = -r;
    }
    return (int)r;
}

long vezes2(long x) {
    return 2 * x;
}

/*
 * 06-condicionais-funcoes ex1:
 *   lea (%rdi,%rsi,1), %rax   ; rax = a + b
 *   lea (%rax,%rdx,4), %rcx   ; rcx = a + b + 4*c
 *   imul %rdi, %rdi           ; rdi = a*a
 *   lea (%rdi,%rsi,2), %rax   ; rax = a*a + 2*b
 *   add %rax, %rdx            ; rdx = a*a + 2*b + c
 *   cmp %rdx, %rcx ; setge %al ; movzbl %al, %eax
 */
int comb_ex1(long a, long b, long c) {
    long lhs = a + b + 4 * c;
    long rhs = a * a + 2 * b + c;
    return lhs >= rhs;
}

/*
 * 06-condicionais-funcoes ex2:
 *   salva a em %rbx (callee-saved), chama vezes2(b) -> %rax
 *   se %rax > a, entao a = a + a; retorna %rax + a
 */
long comb_ex2(long a, long b) {
    long r = vezes2(b);
    if (r > a) {
        a += a;
    }
    return r + a;
}

/*
 * 06-condicionais-funcoes ex3:
 *   cmp %rsi, %rdi seguido de setl/sete/setg gravados em *lt, *eq, *gt
 */
void comb_ex3(long a, long b, int *lt, int *eq, int *gt) {
    *lt = (a < b);
    *eq = (a == b);
    *gt = (a > b);
}

/*
 * 06-condicionais-funcoes ex4:
 *   cmp $0x11, %di ; jle L_le         -> se a <= 17: retorna 18 - a
 *   sub $0x41, %esi ; cmp $0x1, %sil ; ja L_err  -> b == 'A' || b == 'B'
 *   lea -0x11(%rdi), %eax ; ret       -> retorna a - 17
 *   L_err: mov $0xffffffff, %eax      -> retorna -1
 */
int comb_ex4(short a, unsigned char b) {
    if (a <= 17) {
        return 18 - (int)a;
    }
    if (b == 'A' || b == 'B') {
        return (int)a - 17;
    }
    return -1;
}
