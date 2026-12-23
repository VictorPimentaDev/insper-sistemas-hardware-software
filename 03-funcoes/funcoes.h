#ifndef SHS_FUNCOES_H
#define SHS_FUNCOES_H

/* Aula 03 (03-arquitetura-x86/funcoes.c) */
int aula03_funcao1(int a, const int *b);
int aula03_funcao2(int a, int *times_called);

/* Aula 04 (04-funcoes-mov/ex1.o .. ex5): engenharia reversa x86-64 -> C */
int fn_ex1(int a, int b);
void fn_ex2(int a, int *b);
void fn_ex3(int *dst, const int *src);
int fn_ex4(int a, int b);
void fn_ex5(int a, int b, int *quociente, int *resto);

#endif
