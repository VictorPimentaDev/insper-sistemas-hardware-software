#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../01-inteiros/inteiros.h"
#include "../02-ram/ram.h"
#include "../03-funcoes/funcoes.h"
#include "../04-condicionais/condicionais.h"
#include "../05-loops/loops.h"
#include "../06-variaveis-locais/locais.h"
#include "../07-arrays/arrays.h"

static int total_checks = 0;
static int failed_checks = 0;

#define CHECK(cond, msg) do { \
    total_checks++; \
    if (!(cond)) { \
        failed_checks++; \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
    } \
} while (0)

static void test_01_inteiros(void) {
    char buf[65];

    CHECK(u64_para_binario(0xA5ULL, 8, buf, sizeof(buf)) && strcmp(buf, "10100101") == 0,
          "0xA5 em binario 8 bits");
    CHECK(u64_para_binario((uint16_t)-1, 16, buf, sizeof(buf)) &&
          strcmp(buf, "1111111111111111") == 0,
          "(uint16_t)-1 = 16 bits 1");
    CHECK(!u64_para_binario(1, 0, buf, sizeof(buf)), "bits=0 invalido");
    CHECK(!u64_para_binario(1, 8, buf, 8), "buffer curto invalido");

    CHECK(u64_para_hex(0xDEADBEEFULL, 8, buf, sizeof(buf)) && strcmp(buf, "0xdeadbeef") == 0,
          "hex 8 digitos");
    CHECK(u64_para_hex(0x7ULL, 2, buf, sizeof(buf)) && strcmp(buf, "0x07") == 0,
          "hex com zero a esquerda");

    uint64_t val = 0;
    CHECK(parse_u64_base("0b1010_0101", 2, &val) && val == 0xA5ULL, "parse binario com _");
    CHECK(parse_u64_base("0xFF", 16, &val) && val == 255ULL, "parse hex");
    CHECK(parse_u64_base("777", 8, &val) && val == 511ULL, "parse octal");
    CHECK(parse_u64_base("65535", 10, &val) && val == 65535ULL, "parse decimal");
    CHECK(!parse_u64_base("0xGG", 16, &val), "parse hex invalido");
    CHECK(!parse_u64_base("18446744073709551616", 10, &val), "parse uint64 overflow");

    CHECK(extensao_sinal(0xFFULL, 8) == -1, "extensao_sinal 0xFF (8b) = -1");
    CHECK(extensao_sinal(0x80ULL, 8) == -128, "extensao_sinal 0x80 (8b) = -128");
    CHECK(extensao_sinal(0x7FULL, 8) == 127, "extensao_sinal 0x7F (8b) = 127");
    CHECK(extensao_sinal(0x8000ULL, 16) == -32768, "extensao_sinal 0x8000 (16b) = -32768");

    CHECK(truncar_bits(80000ULL, 16) == 14464ULL, "truncar 80000 para 16 bits");
    CHECK(truncar_bits(0x12345ULL, 8) == 0x45ULL, "truncar para 8 bits");

    int32_t s32 = 0;
    CHECK(soma_i32_segura(100, -40, &s32) && s32 == 60, "soma_i32 normal");
    CHECK(!soma_i32_segura(INT32_MAX, 1, &s32), "soma_i32 overflow positivo");
    CHECK(!soma_i32_segura(INT32_MIN, -1, &s32), "soma_i32 overflow negativo");

    uint32_t u32 = 0;
    CHECK(soma_u32_segura(UINT32_MAX - 5U, 5U, &u32) && u32 == UINT32_MAX, "soma_u32 limite");
    CHECK(!soma_u32_segura(UINT32_MAX, 1U, &u32), "soma_u32 overflow");

    CHECK(extrair_campo_bits(0xABCD1234U, 8, 8) == 0x12U, "extrair byte 1");
    CHECK(extrair_campo_bits(0xABCD1234U, 24, 8) == 0xABU, "extrair byte 3");
    CHECK(contar_bits_1(0x0ULL) == 0U, "popcount 0");
    CHECK(contar_bits_1(0xF0F0F0F0ULL) == 16U, "popcount 0xF0F0F0F0");
    CHECK(shift_aritmetico_dir_i32(-16, 2) == -4, "shift aritmetico -16 >> 2 = -4");
    CHECK(shift_aritmetico_dir_i32(-1, 5) == -1, "shift aritmetico -1 >> 5 = -1");
    CHECK(shift_aritmetico_dir_i32(32, 3) == 4, "shift aritmetico 32 >> 3 = 4");
}

static void test_02_ram(void) {
    CHECK(eh_little_endian(), "ARM64/x86-64 e little-endian");
    CHECK(swap_endian16(0x1234U) == 0x3412U, "swap_endian16");
    CHECK(swap_endian32(0x12345678U) == 0x78563412U, "swap_endian32");
    CHECK(swap_endian64(0x0102030405060708ULL) == 0x0807060504030201ULL, "swap_endian64");

    uint32_t x = 0x12345678U;
    char dump[32];
    CHECK(dump_bytes_hex(&x, sizeof(x), dump, sizeof(dump)) &&
          strcmp(dump, "78 56 34 12") == 0,
          "dump little-endian de 0x12345678");

    LayoutPlayer orig = inspecionar_player_original();
    LayoutPlayer comp = inspecionar_player_compacto();
    CHECK(orig.off_icon == 0 && orig.off_level == 8, "padding de 7 bytes apos icon_id");
    CHECK(orig.off_name == 16 && orig.off_score == 40, "alinhamento de score em multiplo de 8");
    CHECK(orig.tamanho_total == 48 && orig.bytes_padding == 11, "player_original = 48B (11B padding)");
    CHECK(comp.tamanho_total == 40 && comp.bytes_padding == 3, "player_compacto = 40B (3B padding)");
    CHECK(comp.tamanho_total < orig.tamanho_total, "reordenacao economiza 8 bytes");

    struct player_original p = {0};
    CHECK(distancia_bytes(&p, &p.score) == (ptrdiff_t)orig.off_score, "distancia_bytes bate com offsetof");
}

static void test_03_funcoes(void) {
    int b = 20;
    CHECK(aula03_funcao1(10, &b) == 30, "aula03_funcao1(10, &20) == 30");

    int calls = 0;
    CHECK(aula03_funcao2(10, &calls) == 11 && calls == 1, "aula03_funcao2 1a chamada");
    CHECK(aula03_funcao2(10, &calls) == 12 && calls == 2, "aula03_funcao2 2a chamada");

    CHECK(fn_ex1(10, 3) == 7 && fn_ex1(3, 10) == -7, "fn_ex1 subtracao");

    int out = 0;
    fn_ex2(5, &out);
    CHECK(out == 15, "fn_ex2(5) -> 15");
    fn_ex2(-10, &out);
    CHECK(out == 0, "fn_ex2(-10) -> 0");

    int src = -9, dst = 0;
    fn_ex3(&dst, &src);
    CHECK(dst == 81, "fn_ex3(-9) -> 81");

    CHECK(fn_ex4(5, 2) == 42 && fn_ex4(2, 2) == 36, "fn_ex4 a*b+32");

    int q = 0, r = 0;
    fn_ex5(10, 3, &q, &r);
    CHECK(q == 3 && r == 1, "fn_ex5(10, 3) -> q=3, r=1");
    fn_ex5(-10, 3, &q, &r);
    CHECK(q == -3 && r == -1, "fn_ex5(-10, 3) -> q=-3, r=-1");
}

static void test_04_condicionais(void) {
    CHECK(cond_ex1(10) == 0 && cond_ex1(11) == 1 && cond_ex1(-5) == 0, "cond_ex1");
    CHECK(cond_ex2(5UL, 10UL) == 1 && cond_ex2(10UL, 10UL) == 1 && cond_ex2(11UL, 10UL) == 0,
          "cond_ex2 unsigned");
    CHECK(cond_ex2((unsigned long)-1L, 0UL) == 0, "cond_ex2 trata -1 como ULONG_MAX");

    CHECK(cond_ex3(5, 2) == 1 && cond_ex3(5, 0) == 0 && cond_ex3(2, 5) == 0 && cond_ex3(-1, -5) == 0,
          "cond_ex3");

    CHECK(cond_fun4(1, 7) == 14 && cond_fun4(0, 7) == 7 && cond_fun4(-3, 7) == 7, "cond_fun4");
    CHECK(cond_ex5(3, 0) == 8 && cond_ex5(3, -1) == 8 && cond_ex5(3, 1) == -1 && cond_ex5(0, -1) == -3,
          "cond_ex5");

    CHECK(cond_ex6(5, 2) == -5, "cond_ex6(5, 2) = -5");
    CHECK(cond_ex6(2, 5) == -5, "cond_ex6(2, 5) = -5");
    CHECK(cond_ex6(0, 5) == 5, "cond_ex6(0, 5) = 5");
    CHECK(cond_ex6(-2, -5) == -2, "cond_ex6(-2, -5) = -2");

    CHECK(comb_ex1(2, 3, 4) == 1, "comb_ex1(2,3,4): 2+3+16=21 >= 4+6+4=14");
    CHECK(comb_ex1(5, 1, 1) == 0, "comb_ex1(5,1,1): 10 < 28");

    CHECK(comb_ex2(3, 5) == 16, "comb_ex2(3,5): r=10>3 -> a=6 -> 16");
    CHECK(comb_ex2(10, 5) == 20, "comb_ex2(10,5): r=10<=10 -> 20");

    int lt = 0, eq = 0, gt = 0;
    comb_ex3(3, 5, &lt, &eq, &gt);
    CHECK(lt == 1 && eq == 0 && gt == 0, "comb_ex3(3,5)");
    comb_ex3(5, 5, &lt, &eq, &gt);
    CHECK(lt == 0 && eq == 1 && gt == 0, "comb_ex3(5,5)");
    comb_ex3(9, 5, &lt, &eq, &gt);
    CHECK(lt == 0 && eq == 0 && gt == 1, "comb_ex3(9,5)");

    CHECK(comb_ex4(17, 'Z') == 1, "comb_ex4(17, Z) = 18-17 = 1");
    CHECK(comb_ex4(0, 'A') == 18, "comb_ex4(0, A) = 18");
    CHECK(comb_ex4(20, 'A') == 3, "comb_ex4(20, A) = 3");
    CHECK(comb_ex4(20, 'B') == 3, "comb_ex4(20, B) = 3");
    CHECK(comb_ex4(20, 'C') == -1, "comb_ex4(20, C) = -1");
    CHECK(comb_ex4(20, '@') == -1, "comb_ex4(20, @) = -1 (wraparound unsigned)");
}

static void test_05_loops(void) {
    CHECK(soma_2n(0) == 1 && soma_2n(1) == 1, "soma_2n base 0 e 1");
    CHECK(soma_2n(2) == 2 && soma_2n(3) == 2, "soma_2n 2 e 3");
    CHECK(soma_2n(10) == 4 && soma_2n(16) == 5, "soma_2n 10 e 16");
    CHECK(soma_2n(0x80000000U) == 32, "soma_2n unsigned MSB = 32");

    CHECK(funcao_slide(10, 20) == 110, "funcao_slide(10,20) = 11 * 10 = 110");
    CHECK(funcao_slide(5, 3) == 0, "funcao_slide(5,3) = 0 (loop nao executa)");
    CHECK(funcao_slide(7, 7) == 7, "funcao_slide(7,7) = 7");

    CHECK(soma_faixa(1, 100) == 5050, "soma_faixa(1..100)");
    CHECK(fatorial_iter(0) == 1 && fatorial_iter(5) == 120 && fatorial_iter(12) == 479001600ULL,
          "fatorial_iter");
    CHECK(mdc_euclides(48, 18) == 6 && mdc_euclides(17, 13) == 1 && mdc_euclides(0, 9) == 9,
          "mdc_euclides");
}

static void test_06_locais(void) {
    int a = 0, b = 0;
    locais_func1(&a, &b);
    CHECK(a == 11 && b == 13, "locais_func1 reproduz ex2: a=11, b=13");

    int p = 41;
    locais_func2(&p);
    CHECK(p == 42, "locais_func2 incrementa por ponteiro");

    CHECK(strcmp(classifica_sinal(-1), "Negativo") == 0, "classifica_sinal(-1)");
    CHECK(strcmp(classifica_sinal(0), "Positivo!") == 0, "classifica_sinal(0) cai no else de js");
    CHECK(strcmp(classifica_sinal(42), "Positivo!") == 0, "classifica_sinal(42)");

    int x = 9, y = -2, z = 4;
    ordena3(&x, &y, &z);
    CHECK(x == -2 && y == 4 && z == 9, "ordena3");
}

static void test_07_arrays(void) {
    int v1[] = {1, 2, 3, 4, 5};
    CHECK(arr_soma(v1, 5) == 15, "arr_soma normal");
    CHECK(arr_soma(v1, 0) == 0, "arr_soma n=0");

    int t1[] = {3, 4, 10};
    int t2[] = {5, 5, 10};
    CHECK(arr_soma_menor_terceiro(t1) == 1, "3+4 < 10");
    CHECK(arr_soma_menor_terceiro(t2) == 0, "5+5 nao e < 10");

    int v2[] = {0, 4, -7, -1};
    int v3[] = {-3, 1, 2};
    int v4[] = {0, 1, 2};
    CHECK(arr_first_neg(v2, 4) == 2, "arr_first_neg meio");
    CHECK(arr_first_neg(v3, 3) == 0, "arr_first_neg inicio");
    CHECK(arr_first_neg(v4, 3) == 3, "arr_first_neg sem negativo retorna n");
    CHECK(arr_first_neg(v4, 0) == 0, "arr_first_neg n=0");

    unsigned short u[3] = {99, 99, 99};
    rev_preenche_u16(u);
    CHECK(u[0] == 0 && u[1] == 10 && u[2] == 20, "rev_preenche_u16");

    int m[5] = {0};
    rev_preenche_mult10(m, 5);
    CHECK(m[0] == 0 && m[1] == 10 && m[4] == 40, "rev_preenche_mult10");

    CHECK(rev_soma_multiplos4(1) == 0, "rev_soma_multiplos4(1) = 0");
    CHECK(rev_soma_multiplos4(5) == 40, "rev_soma_multiplos4(5) = 4*(1+2+3+4) = 40");
}

int main(void) {
    test_01_inteiros();
    test_02_ram();
    test_03_funcoes();
    test_04_condicionais();
    test_05_loops();
    test_06_locais();
    test_07_arrays();

    printf("Resultados: %d/%d verificacoes passaram.\n",
           total_checks - failed_checks, total_checks);
    return failed_checks == 0 ? 0 : 1;
}
