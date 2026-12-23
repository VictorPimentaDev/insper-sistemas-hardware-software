#include "inteiros.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>

bool u64_para_binario(uint64_t valor, unsigned int bits, char *saida, size_t tam) {
    if (saida == NULL || bits == 0 || bits > 64 || tam < (size_t)bits + 1) {
        return false;
    }
    for (unsigned int i = 0; i < bits; i++) {
        unsigned int shift = bits - 1 - i;
        saida[i] = ((valor >> shift) & 1ULL) ? '1' : '0';
    }
    saida[bits] = '\0';
    return true;
}

bool u64_para_hex(uint64_t valor, unsigned int digitos, char *saida, size_t tam) {
    static const char HEX[] = "0123456789abcdef";
    if (saida == NULL || digitos == 0 || digitos > 16 || tam < (size_t)digitos + 3) {
        return false;
    }
    saida[0] = '0';
    saida[1] = 'x';
    for (unsigned int i = 0; i < digitos; i++) {
        unsigned int shift = (digitos - 1 - i) * 4;
        saida[2 + i] = HEX[(valor >> shift) & 0xFULL];
    }
    saida[2 + digitos] = '\0';
    return true;
}

static int digito_para_valor(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

bool parse_u64_base(const char *texto, int base, uint64_t *resultado) {
    if (texto == NULL || resultado == NULL) {
        return false;
    }
    if (base != 2 && base != 8 && base != 10 && base != 16) {
        return false;
    }
    while (*texto != '\0' && isspace((unsigned char)*texto)) {
        texto++;
    }
    if (base == 16 && texto[0] == '0' && (texto[1] == 'x' || texto[1] == 'X')) {
        texto += 2;
    } else if (base == 2 && texto[0] == '0' && (texto[1] == 'b' || texto[1] == 'B')) {
        texto += 2;
    }
    if (*texto == '\0') {
        return false;
    }

    uint64_t acc = 0;
    size_t lidos = 0;
    for (; *texto != '\0'; texto++) {
        if (*texto == '_') {
            continue;
        }
        int d = digito_para_valor(*texto);
        if (d < 0 || d >= base) {
            return false;
        }
        if (acc > (UINT64_MAX - (uint64_t)d) / (uint64_t)base) {
            return false;
        }
        acc = acc * (uint64_t)base + (uint64_t)d;
        lidos++;
    }
    if (lidos == 0) {
        return false;
    }
    *resultado = acc;
    return true;
}

int64_t extensao_sinal(uint64_t bruto, unsigned int bits) {
    if (bits == 0 || bits >= 64) {
        return (int64_t)bruto;
    }
    uint64_t mascara = (1ULL << bits) - 1ULL;
    uint64_t v = bruto & mascara;
    uint64_t bit_sinal = 1ULL << (bits - 1);
    if (v & bit_sinal) {
        v |= ~mascara;
    }
    return (int64_t)v;
}

uint64_t truncar_bits(uint64_t valor, unsigned int bits) {
    if (bits == 0) {
        return 0;
    }
    if (bits >= 64) {
        return valor;
    }
    return valor & ((1ULL << bits) - 1ULL);
}

bool soma_i32_segura(int32_t a, int32_t b, int32_t *resultado) {
    if (resultado == NULL) {
        return false;
    }
    int64_t soma = (int64_t)a + (int64_t)b;
    if (soma < INT32_MIN || soma > INT32_MAX) {
        return false;
    }
    *resultado = (int32_t)soma;
    return true;
}

bool soma_u32_segura(uint32_t a, uint32_t b, uint32_t *resultado) {
    if (resultado == NULL) {
        return false;
    }
    if (a > UINT32_MAX - b) {
        return false;
    }
    *resultado = a + b;
    return true;
}

uint32_t extrair_campo_bits(uint32_t valor, unsigned int lsb, unsigned int largura) {
    if (lsb >= 32 || largura == 0) {
        return 0;
    }
    if (largura >= 32 - lsb) {
        return valor >> lsb;
    }
    uint32_t mascara = (1U << largura) - 1U;
    return (valor >> lsb) & mascara;
}

unsigned int contar_bits_1(uint64_t valor) {
    unsigned int total = 0;
    while (valor != 0) {
        valor &= (valor - 1ULL);
        total++;
    }
    return total;
}

int32_t shift_aritmetico_dir_i32(int32_t valor, unsigned int k) {
    if (k == 0) {
        return valor;
    }
    if (k >= 32) {
        return valor < 0 ? -1 : 0;
    }
    uint32_t u = (uint32_t)valor;
    uint32_t shifted = u >> k;
    if (valor < 0) {
        uint32_t fill = ~0U << (32 - k);
        shifted |= fill;
    }
    return (int32_t)shifted;
}
