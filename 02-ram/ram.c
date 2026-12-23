#include "ram.h"

#include <stdio.h>

bool eh_little_endian(void) {
    uint32_t x = 0x01020304U;
    const unsigned char *p = (const unsigned char *)&x;
    return p[0] == 0x04U;
}

uint16_t swap_endian16(uint16_t v) {
    return (uint16_t)((v >> 8) | (v << 8));
}

uint32_t swap_endian32(uint32_t v) {
    return ((v & 0x000000FFU) << 24) |
           ((v & 0x0000FF00U) << 8)  |
           ((v & 0x00FF0000U) >> 8)  |
           ((v & 0xFF000000U) >> 24);
}

uint64_t swap_endian64(uint64_t v) {
    return ((v & 0x00000000000000FFULL) << 56) |
           ((v & 0x000000000000FF00ULL) << 40) |
           ((v & 0x0000000000FF0000ULL) << 24) |
           ((v & 0x00000000FF000000ULL) << 8)  |
           ((v & 0x000000FF00000000ULL) >> 8)  |
           ((v & 0x0000FF0000000000ULL) >> 24) |
           ((v & 0x00FF000000000000ULL) >> 40) |
           ((v & 0xFF00000000000000ULL) >> 56);
}

bool dump_bytes_hex(const void *ptr, size_t n, char *saida, size_t tam) {
    static const char HEX[] = "0123456789abcdef";
    if (ptr == NULL || saida == NULL) {
        return false;
    }
    if (n == 0) {
        if (tam < 1) return false;
        saida[0] = '\0';
        return true;
    }
    size_t necessario = n * 3;
    if (tam < necessario) {
        return false;
    }
    const unsigned char *bytes = (const unsigned char *)ptr;
    size_t pos = 0;
    for (size_t i = 0; i < n; i++) {
        if (i > 0) {
            saida[pos++] = ' ';
        }
        saida[pos++] = HEX[(bytes[i] >> 4) & 0xFU];
        saida[pos++] = HEX[bytes[i] & 0xFU];
    }
    saida[pos] = '\0';
    return true;
}

LayoutPlayer inspecionar_player_original(void) {
    size_t uteis = sizeof(char) + sizeof(long) + 20 * sizeof(char) + sizeof(long);
    size_t total = sizeof(struct player_original);
    LayoutPlayer l = {
        .tamanho_total = total,
        .off_icon = offsetof(struct player_original, icon_id),
        .off_level = offsetof(struct player_original, level),
        .off_name = offsetof(struct player_original, name),
        .off_score = offsetof(struct player_original, score),
        .bytes_uteis = uteis,
        .bytes_padding = total - uteis,
    };
    return l;
}

LayoutPlayer inspecionar_player_compacto(void) {
    size_t uteis = sizeof(char) + sizeof(long) + 20 * sizeof(char) + sizeof(long);
    size_t total = sizeof(struct player_compacto);
    LayoutPlayer l = {
        .tamanho_total = total,
        .off_icon = offsetof(struct player_compacto, icon_id),
        .off_level = offsetof(struct player_compacto, level),
        .off_name = offsetof(struct player_compacto, name),
        .off_score = offsetof(struct player_compacto, score),
        .bytes_uteis = uteis,
        .bytes_padding = total - uteis,
    };
    return l;
}

ptrdiff_t distancia_bytes(const void *inicio, const void *fim) {
    const unsigned char *a = (const unsigned char *)inicio;
    const unsigned char *b = (const unsigned char *)fim;
    return b - a;
}
