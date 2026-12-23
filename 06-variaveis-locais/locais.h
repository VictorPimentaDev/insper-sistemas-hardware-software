#ifndef SHS_LOCAIS_H
#define SHS_LOCAIS_H

/* 08-variaveis-locais/ex2: func2 incrementa *p; func1 aloca a=10, b=11 na pilha. */
void locais_func2(int *p);
void locais_func1(int *out_a, int *out_b);

/* 08-variaveis-locais/ex3: cmpl $0, x ; js -> "Negativo" senao "Positivo!". */
const char *classifica_sinal(int x);

/* Ordena tres inteiros no local (passagem por endereco na pilha). */
void ordena3(int *a, int *b, int *c);

#endif
