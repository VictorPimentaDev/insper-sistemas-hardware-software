#ifndef SHS_LOOPS_H
#define SHS_LOOPS_H

#include <stdint.h>

/* 07-loops/ex1 (<soma_2n>): shrl %edi enquanto n > 1 (unsigned). */
int soma_2n(unsigned int n);

/* 07-loops/exslide (<funcao>): soma a repetidamente enquanto i vai de a ate b. */
int funcao_slide(int a, int b);

/* Exercicios complementares de loops em C/Assembly. */
long soma_faixa(int inicio, int fim);
uint64_t fatorial_iter(unsigned int n);
unsigned int mdc_euclides(unsigned int a, unsigned int b);

#endif
