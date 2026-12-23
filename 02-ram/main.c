#include "ram.h"

#include <stdio.h>

int main(void) {
    printf("Arquitetura: %s\n", eh_little_endian() ? "little-endian" : "big-endian");

    uint32_t x = 0x12345678U;
    char dump[32];
    dump_bytes_hex(&x, sizeof(x), dump, sizeof(dump));
    printf("0x12345678 na RAM: %s\n", dump);

    LayoutPlayer orig = inspecionar_player_original();
    LayoutPlayer comp = inspecionar_player_compacto();
    printf("player_original: sizeof=%zu (uteis=%zu, padding=%zu) offsets=[icon=%zu, level=%zu, name=%zu, score=%zu]\n",
           orig.tamanho_total, orig.bytes_uteis, orig.bytes_padding,
           orig.off_icon, orig.off_level, orig.off_name, orig.off_score);
    printf("player_compacto: sizeof=%zu (uteis=%zu, padding=%zu) offsets=[level=%zu, score=%zu, name=%zu, icon=%zu]\n",
           comp.tamanho_total, comp.bytes_uteis, comp.bytes_padding,
           comp.off_level, comp.off_score, comp.off_name, comp.off_icon);
    return 0;
}
