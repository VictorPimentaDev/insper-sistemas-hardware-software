#ifndef SHS_RAM_H
#define SHS_RAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Struct original da Aula 02 (parte1.c): sofre padding entre campos. */
struct player_original {
    char icon_id;
    long level;
    char name[20];
    long score;
};

/* Mesmos campos reordenados por alinhamento decrescente (menos padding). */
struct player_compacto {
    long level;
    long score;
    char name[20];
    char icon_id;
};

typedef struct {
    size_t tamanho_total;
    size_t off_icon;
    size_t off_level;
    size_t off_name;
    size_t off_score;
    size_t bytes_uteis;
    size_t bytes_padding;
} LayoutPlayer;

bool eh_little_endian(void);
uint16_t swap_endian16(uint16_t v);
uint32_t swap_endian32(uint32_t v);
uint64_t swap_endian64(uint64_t v);

/* Escreve dump hexadecimal dos n bytes apontados por ptr ("aa bb cc ..."). */
bool dump_bytes_hex(const void *ptr, size_t n, char *saida, size_t tam);

LayoutPlayer inspecionar_player_original(void);
LayoutPlayer inspecionar_player_compacto(void);

/* Calcula diferenca em bytes entre dois enderecos no mesmo objeto. */
ptrdiff_t distancia_bytes(const void *inicio, const void *fim);

#endif
