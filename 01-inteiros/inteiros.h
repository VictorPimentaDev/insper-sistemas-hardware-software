#ifndef SHS_INTEIROS_H
#define SHS_INTEIROS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Formata valor sem sinal em binario com exatamente bits digitos (1..64). */
bool u64_para_binario(uint64_t valor, unsigned int bits, char *saida, size_t tam);

/* Formata valor em hexadecimal com prefixo "0x" e digitos hex (1..16). */
bool u64_para_hex(uint64_t valor, unsigned int digitos, char *saida, size_t tam);

/* Converte string em base 2, 8, 10 ou 16 (prefixo opcional 0b/0x) para uint64_t. */
bool parse_u64_base(const char *texto, int base, uint64_t *resultado);

/* Extensao de sinal de um inteiro de bits (1..63) em complemento de 2 para int64_t. */
int64_t extensao_sinal(uint64_t bruto, unsigned int bits);

/* Truncamento para os bits menos significativos (1..64). */
uint64_t truncar_bits(uint64_t valor, unsigned int bits);

/* Soma segura de int32_t: retorna false se houver overflow (sem UB). */
bool soma_i32_segura(int32_t a, int32_t b, int32_t *resultado);

/* Soma segura de uint32_t: retorna false se houver carry/wraparound. */
bool soma_u32_segura(uint32_t a, uint32_t b, uint32_t *resultado);

/* Extrai campo de bits [lsb .. lsb+largura-1] (0-indexed). */
uint32_t extrair_campo_bits(uint32_t valor, unsigned int lsb, unsigned int largura);

/* Conta bits iguais a 1 (popcount). */
unsigned int contar_bits_1(uint64_t valor);

/* Shift aritmetico a direita de int32_t sem depender de implementacao. */
int32_t shift_aritmetico_dir_i32(int32_t valor, unsigned int k);

#endif
