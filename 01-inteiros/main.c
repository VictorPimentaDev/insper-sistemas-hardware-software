#include "inteiros.h"

#include <inttypes.h>
#include <stdio.h>

int main(void) {
    char bin[65];
    char hex[19];

    uint16_t u16 = (uint16_t)-1;
    u64_para_binario(u16, 16, bin, sizeof(bin));
    u64_para_hex(u16, 4, hex, sizeof(hex));
    printf("unsigned short (-1) = %u | bin=%s | hex=%s\n", u16, bin, hex);

    uint64_t trunc = truncar_bits(80000ULL, 16);
    printf("80000 truncado para 16 bits = %" PRIu64 " (80000 mod 65536)\n", trunc);

    int64_t ext = extensao_sinal(0xF6ULL, 8);
    printf("extensao_sinal(0xF6, 8 bits) = %" PRId64 "\n", ext);

    int32_t r = 0;
    printf("INT32_MAX + 1 segura? %s\n", soma_i32_segura(INT32_MAX, 1, &r) ? "sim" : "overflow");
    printf("popcount(0xDEADBEEF) = %u\n", contar_bits_1(0xDEADBEEFULL));
    return 0;
}
