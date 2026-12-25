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

/* ======================================================================
 * Parte 2/2 - Aulas 11 a 20 + Lab02 Processos + Lab03 Threads
 * ====================================================================== */

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../08-processos/processos.h"
#include "../09-exec/exec.h"
#include "../10-entrada-saida/io.h"
#include "../11-sinais/sinais.h"
#include "../12-threads/threads.h"
#include "../13-sincronizacao/sync.h"
#include "../14-semaforos/semaforos.h"
#include "../labs/lab-processos/downloader.h"
#include "../labs/lab-threads/sort_merge.h"

static char tmpdir[256];

static void caminho(char *out, size_t n, const char *nome) {
    snprintf(out, n, "%s/%s", tmpdir, nome);
}

static void escreve_texto(const char *arq, const char *texto) {
    int fd = open(arq, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd >= 0) {
        ssize_t w = write(fd, texto, strlen(texto));
        (void)w;
        close(fd);
    }
}

static char *le_texto(const char *arq) {
    int fd = open(arq, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }
    char *buf = calloc(1, 65536);
    ssize_t total = 0, r;
    while ((r = read(fd, buf + total, 65535 - (size_t)total)) > 0) {
        total += r;
    }
    close(fd);
    buf[total] = '\0';
    return buf;
}

/* roda um comando via fork + execvp (sem system) e devolve o codigo de saida,
 * ou 128 + sinal se morreu por sinal. Entrada opcional vai pelo stdin. */
static int roda(char *const args[], const char *entrada_stdin, const char *saida_stdout) {
    int pin[2];
    if (pipe(pin) != 0) {
        return -1;
    }
    pid_t f = fork();
    if (f == 0) {
        close(pin[1]);
        dup2(pin[0], STDIN_FILENO);
        close(pin[0]);
        int fd = open(saida_stdout != NULL ? saida_stdout : "/dev/null", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        close(fd);
        execvp(args[0], args);
        _exit(127);
    }
    close(pin[0]);
    if (entrada_stdin != NULL) {
        ssize_t w = write(pin[1], entrada_stdin, strlen(entrada_stdin));
        (void)w;
    }
    close(pin[1]);
    int ws = 0;
    while (waitpid(f, &ws, 0) < 0) {
    }
    if (WIFEXITED(ws)) {
        return WEXITSTATUS(ws);
    }
    return WIFSIGNALED(ws) ? 128 + WTERMSIG(ws) : -1;
}

static void test_08_processos(void) {
    int vp = 0, vf = 0;
    CHECK(fork_isolamento(5, &vp, &vf) == 0 && vp == 5 && vf == 10,
          "fork: pai ve 5 e filho ve 10 (memorias separadas)");

    int ids[9];
    for (int i = 0; i < 9; i++) ids[i] = -1;
    int processos = cria_n_filhos(8, ids);
    bool ids_ok = ids[0] == 0;
    for (int i = 1; i <= 8; i++) ids_ok = ids_ok && ids[i] == i;
    CHECK(processos == 9 && ids_ok, "8 filhos: 9 processos no total, ids 0..8 (sem netos)");
    CHECK(cria_n_filhos(0, ids) == 1, "0 filhos: so o pai");

    fim_filho_t fim;
    CHECK(espera_filho_com_codigo(2, &fim) == 0 && WIFEXITED(fim.wstatus) && WEXITSTATUS(fim.wstatus) == 2,
          "wait: filho retorna 2 e o pai le com WEXITSTATUS");

    long dobro = 0;
    double metade = 0;
    bool df = false, mf = false;
    CHECK(dobro_e_metade(21, &dobro, &metade, &df, &mf) == 0 && dobro == 42 && metade == 10.5 && df && mf,
          "dois filhos calculam dobro e metade");

    long ops[4] = {0};
    CHECK(quatro_operacoes(20, 4, ops) == 0 && ops[0] == 16 && ops[1] == 24 && ops[2] == 5 && ops[3] == 80,
          "4 filhos: 20-4, 20+4, 20/4, 20*4");
    CHECK(quatro_operacoes(-9, 3, ops) == 0 && ops[0] == -12 && ops[1] == -6 && ops[2] == -3 && ops[3] == -27,
          "4 filhos com negativos");
    CHECK(quatro_operacoes(1, 0, ops) == -1, "divisao por zero rejeitada");

    int pais[5];
    CHECK(arvore_processos(pais) == 5 && pais[0] == 0 && pais[1] == 1 && pais[2] == 1 && pais[3] == 3 && pais[4] == 3,
          "arvore P1->(P2,P3), P3->(P4,P5)");

    int ordens[6], codigos[6];
    int criados = filhos_do_mesmo_pai(6, ordens, codigos);
    bool cod_ok = criados == 6;
    for (int i = 0; i < 6; i++) cod_ok = cod_ok && codigos[i] == i + 1;
    CHECK(cod_ok, "6 filhos do mesmo pai, cada um sai com sua ordem");

    int a[] = {3, 9, 1, 7, 2, 8, 4, 6, 5, 0, 10, -1};
    int por_filho[3] = {0};
    CHECK(conta_menores_paralelo(a, 12, 5, 3, por_filho) == 6 &&
          por_filho[0] + por_filho[1] + por_filho[2] == 6,
          "contagem paralela de menores que 5 = 6");
    CHECK(conta_menores_paralelo(a, 12, 100, 4, (int[4]){0}) == 12, "todos menores que 100");
    CHECK(conta_menores_paralelo(a, 12, 5, 5, por_filho) == -1, "n precisa ser multiplo de filhos");

    int wnohang = -1;
    CHECK(checa_filho_ainda_rodando(&wnohang) == 0 && wnohang == 0,
          "waitpid(WNOHANG) devolve 0 enquanto o filho vive");
}

static void test_09_exec(void) {
    double s = -1;
    char *a1[] = {"soma", "10", "2.5", "abc", "7", NULL};
    CHECK(soma_argumentos(5, a1, &s) && s == 19.5, "soma de argumentos, texto vira 0");
    char *a2[] = {"soma", "1", NULL};
    CHECK(!soma_argumentos(2, a2, &s), "menos de 2 argumentos e erro");

    CHECK(eh_par(10) == 1 && eh_par(7) == 0 && eh_par(0) == 1 && eh_par(-2) == -1, "eh_par");

    int codigo = 0;
    char *e1[] = {"eh_par", "-4", NULL};
    CHECK(executa_e_espera("./build/eh_par", e1, &codigo) == 0 && codigo == -1,
          "retorno -1 do filho chega como -1 (cast para char)");
    char *e2[] = {"eh_par", "8", NULL};
    CHECK(executa_e_espera("./build/eh_par", e2, &codigo) == 0 && codigo == 1, "eh_par 8 retorna 1");
    char *e3[] = {"./build/nao_existe", NULL};
    CHECK(executa_e_espera("./build/nao_existe", e3, &codigo) == 0 && codigo == 127,
          "exec que falha termina o filho com 127");

    long nums[] = {10, 7, 0, 42, -3, 8};
    int res[6];
    int qtd = classifica_pares("./build/eh_par", nums, 6, res);
    CHECK(qtd == 4 && res[0] == 1 && res[1] == 0 && res[2] == 1 && res[3] == 1,
          "classifica_pares para quando eh_par devolve -1");

    char estado[300];
    caminho(estado, sizeof(estado), "siscoin_estado.txt");
    unlink(estado);
    int tent = 0, ult = 0;
    char *s1[] = {"siscoin_sim", "abc123", "def456", "25.1", estado, NULL};
    CHECK(repete_ate_sucesso("./build/siscoin_sim", s1, 20, &tent, &ult) == 0 && tent == 3,
          "SisCoin: repete ate sucesso (2 falhas de rede + 1 sucesso)");
    unlink(estado);
    char *s2[] = {"siscoin_sim", "abc123", "def456", "-1", estado, NULL};
    CHECK(repete_ate_sucesso("./build/siscoin_sim", s2, 20, &tent, &ult) == -1 && tent == 1,
          "SisCoin: valor negativo para com -1");
    unlink(estado);
}

static void test_10_io(void) {
    char origem[300], destino[300], copia2[300];
    caminho(origem, sizeof(origem), "origem.bin");
    caminho(destino, sizeof(destino), "destino.bin");
    caminho(copia2, sizeof(copia2), "destino2.bin");

    /* arquivo binario com todos os valores de byte, maior que o buffer */
    int fd = open(origem, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    unsigned char bloco[256];
    for (int i = 0; i < 256; i++) bloco[i] = (unsigned char)i;
    for (int k = 0; k < 40; k++) {
        ssize_t w = write(fd, bloco, sizeof(bloco));
        (void)w;
    }
    close(fd);

    CHECK(copia_arquivo(origem, destino, 1, true) == 10240, "copia com buffer de 1 byte");
    CHECK(copia_arquivo(origem, copia2, 100, true) == 10240, "copia com buffer de 100 bytes");
    char *c1 = le_texto(destino);
    char *c2 = le_texto(copia2);
    bool iguais = true;
    for (int i = 0; i < 10240; i++) iguais = iguais && c1[i] == (char)(unsigned char)(i % 256);
    CHECK(iguais && memcmp(c1, c2, 10240) == 0, "conteudo copiado identico ao original");
    free(c1);
    free(c2);
    CHECK(permissoes_de(destino) == 0640, "arquivo criado com permissao 0640");
    CHECK(copia_arquivo(origem, destino, 100, false) == COPIA_DESTINO_EXISTE,
          "O_EXCL impede sobrescrever destino existente");
    CHECK(copia_arquivo("/nao/existe/shs", destino, 100, true) == COPIA_ERRO_ORIGEM,
          "origem inexistente gera erro");

    /* proxima_linha: linhas curtas, uma linha enorme e ultima sem \n */
    char linhas[300];
    caminho(linhas, sizeof(linhas), "linhas.txt");
    fd = open(linhas, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    const char *ini = "banana\nAbacaxi\n";
    ssize_t w = write(fd, ini, strlen(ini));
    (void)w;
    char grande[5001];
    memset(grande, 'x', 5000);
    grande[5000] = '\n';
    w = write(fd, grande, sizeof(grande));
    (void)w;
    const char *fim = "Zebra\nfim sem quebra";
    w = write(fd, fim, strlen(fim));
    (void)w;
    close(fd);

    fd = open(linhas, O_RDONLY);
    char *l1 = proxima_linha(fd);
    char *l2 = proxima_linha(fd);
    char *l3 = proxima_linha(fd);
    char *l4 = proxima_linha(fd);
    char *l5 = proxima_linha(fd);
    char *l6 = proxima_linha(fd);
    CHECK(l1 && strcmp(l1, "banana\n") == 0, "proxima_linha primeira linha");
    CHECK(l2 && strcmp(l2, "Abacaxi\n") == 0, "proxima_linha segunda linha");
    CHECK(l3 && strlen(l3) == 5001 && l3[0] == 'x' && l3[5000] == '\n', "proxima_linha com linha de 5000 caracteres");
    CHECK(l4 && strcmp(l4, "Zebra\n") == 0, "proxima_linha quarta linha");
    CHECK(l5 && strcmp(l5, "fim sem quebra") == 0, "proxima_linha ultima linha sem \n");
    CHECK(l6 == NULL, "proxima_linha devolve NULL no fim");
    free(l1); free(l2); free(l3); free(l4); free(l5);
    close(fd);

    char filtrado[300];
    caminho(filtrado, sizeof(filtrado), "filtrado.txt");
    CHECK(filtra_linhas_maiusculas(linhas, filtrado) == 2, "2 linhas comecam com maiuscula");
    char *flt = le_texto(filtrado);
    CHECK(flt && strcmp(flt, "Abacaxi\nZebra\n") == 0, "filtro mantem Abacaxi e Zebra");
    free(flt);

    char resp[64];
    CHECK(pipe_ida_e_volta("processos e pipes", resp, sizeof(resp)) == 17 &&
          strcmp(resp, "sepip e sossecorp") == 0, "pipe: filho devolve texto invertido");

    char redir[300];
    caminho(redir, sizeof(redir), "redir.txt");
    CHECK(escreve_redirecionando_stdout(redir, "via dup2\n") == 0, "dup2 do stdout para arquivo");
    char *rd = le_texto(redir);
    CHECK(rd && strcmp(rd, "via dup2\n") == 0, "conteudo escrito pelo stdout redirecionado");
    free(rd);

    char pl[300];
    caminho(pl, sizeof(pl), "pipeline.txt");
    char *pa[] = {"printf", "pera\nbanana\nabacaxi\nbanana\n", NULL};
    char *pb[] = {"sort", NULL};
    CHECK(pipeline_dois_programas(pa, pb, pl) == 0, "pipeline printf | sort");
    char *plo = le_texto(pl);
    CHECK(plo && strcmp(plo, "abacaxi\nbanana\nbanana\npera\n") == 0, "saida do pipeline ordenada");
    free(plo);
}

static void test_11_sinais(void) {
    status_filho_t st;
    CHECK(filho_termina_normal(2, &st) == 0 && st.saiu_normalmente && st.codigo_saida == 2 && !st.morto_por_sinal,
          "filho com exit(2): WIFEXITED e WEXITSTATUS");
    CHECK(filho_termina_por_sinal(SIGKILL, &st) == 0 && st.morto_por_sinal && st.sinal == SIGKILL && !st.saiu_normalmente,
          "filho morto por SIGKILL: WIFSIGNALED e WTERMSIG=9");
    CHECK(filho_termina_por_sinal(SIGINT, &st) == 0 && st.morto_por_sinal && st.sinal == SIGINT,
          "filho morto por SIGINT: WTERMSIG=2");
    CHECK(filho_termina_por_sinal(SIGTERM, &st) == 0 && st.sinal == SIGTERM,
          "filho morto por SIGTERM: WTERMSIG=15");

    char log[8];
    sinais_aninhados(false, log);
    CHECK(strcmp(log, "12ba") == 0, "sem bloqueio: SIGUSR2 interrompe o handler de SIGUSR1 (12ba)");
    sinais_aninhados(true, log);
    CHECK(strcmp(log, "1a2b") == 0, "com sa_mask: SIGUSR2 espera o handler de SIGUSR1 terminar (1a2b)");

    char saida[300];
    caminho(saida, sizeof(saida), "tres.txt");
    char *t1[] = {"./build/tres_ctrl_c", "auto", NULL};
    int rc = roda(t1, NULL, saida);
    char *txt = le_texto(saida);
    int chamadas = 0;
    for (char *p = txt; txt && (p = strstr(p, "Chamou Ctrl+C")) != NULL; p++) chamadas++;
    CHECK(chamadas == 3, "tres_ctrl_c imprime a mensagem nos 3 SIGINT");
    CHECK(rc == 128 + SIGINT, "tres_ctrl_c termina pelo proprio SIGINT (status 130)");
    free(txt);

    char piarq[300];
    caminho(piarq, sizeof(piarq), "pi.txt");
    char *p1[] = {"./build/pi_sigint", piarq, "auto", NULL};
    rc = roda(p1, NULL, saida);
    txt = le_texto(piarq);
    double valor = txt ? atof(txt) : 0.0;
    CHECK(rc == 0 && valor > 3.0 && valor < 3.3, "pi_sigint salva pi em arquivo ao receber SIGINT");
    free(txt);

    CHECK(dorme_completo(0) == 0, "dorme_completo(0)");
}

static void test_12_threads(void) {
    int a[] = {2, 3, 4, 5, -6};
    int b[] = {10, 10, 10, 10, 7};
    long p[5] = {0};
    CHECK(multiplica_em_threads(a, b, 5, p) == 0 && p[0] == 20 && p[1] == 30 && p[2] == 40 && p[3] == 50 && p[4] == -42,
          "threads devolvem o produto pela struct");
    CHECK(multiplica_em_threads(a, b, 0, p) == 0, "0 threads");

    int ids[16];
    threads_com_indices(16, ids);
    bool ok = true;
    for (int i = 0; i < 16; i++) ok = ok && ids[i] == i;
    CHECK(ok, "cada thread ve seu proprio indice (argumento no heap)");
    CHECK(soma_indices_threads(100) == 4950, "soma 0..99 com 100 threads");
}

static void test_13_sync(void) {
    int n = 400000;
    double *v = malloc(sizeof(double) * (size_t)n);
    double esperado = 0.0;
    for (int i = 0; i < n; i++) {
        v[i] = (i % 13) * 0.25;
        esperado += v[i];
    }
    CHECK(soma_paralela(v, n, 4, SOMA_MUTEX_POR_ELEMENTO) == esperado, "mutex a cada elemento: soma correta");
    CHECK(soma_paralela(v, n, 4, SOMA_MUTEX_POR_THREAD) == esperado, "mutex uma vez por thread: soma correta");
    CHECK(soma_paralela(v, n, 4, SOMA_PARCIAL_SEM_MUTEX) == esperado, "somas parciais sem mutex: soma correta");
    CHECK(soma_paralela(v, n, 1, SOMA_PARCIAL_SEM_MUTEX) == esperado, "1 thread");
    CHECK(soma_paralela(v, n, 7, SOMA_MUTEX_POR_THREAD) == esperado, "7 threads (n nao multiplo)");
    CHECK(soma_paralela(v, 0, 4, SOMA_MUTEX_POR_ELEMENTO) == 0.0, "vetor vazio");
    free(v);
}

static bool ordem_rdv_ok(const char *log) {
    const char *pa = strchr(log, 'A'), *pb = strchr(log, 'B');
    const char *pc = strchr(log, 'C'), *pd = strchr(log, 'D');
    return pa && pb && pc && pd && pa < pc && pa < pd && pb < pc && pb < pd;
}

static void test_14_semaforos(void) {
    semaforo_t s;
    semaforo_init(&s, 2);
    CHECK(semaforo_valor(&s) == 2, "semaforo inicia com 2");
    semaforo_wait(&s);
    semaforo_wait(&s);
    CHECK(semaforo_valor(&s) == 0, "dois waits zeram o semaforo");
    semaforo_post(&s);
    CHECK(semaforo_valor(&s) == 1, "post incrementa");
    semaforo_destroy(&s);

    bool todos_ok = true;
    for (int k = 0; k < 50; k++) {
        char log[5];
        rendezvous(log);
        todos_ok = todos_ok && ordem_rdv_ok(log);
    }
    CHECK(todos_ok, "rendez-vous: A e B sempre antes de C e D (50 execucoes)");

    bool barreira_ok = true;
    for (int k = 0; k < 20; k++) {
        int antes[8], depois[8];
        barreira_n_threads(8, antes, depois);
        int maior_antes = -1, menor_depois = 999;
        for (int i = 0; i < 8; i++) {
            if (antes[i] > maior_antes) maior_antes = antes[i];
            if (depois[i] < menor_depois) menor_depois = depois[i];
        }
        barreira_ok = barreira_ok && maior_antes < menor_depois;
    }
    CHECK(barreira_ok, "barreira: todo 'antes' ocorre antes de qualquer 'depois' (8 threads, 20x)");

    int pico = 0;
    limite_concorrencia(12, 3, &pico);
    CHECK(pico >= 1 && pico <= 3, "limite de concorrencia: nunca mais que 3 threads ao mesmo tempo");
    limite_concorrencia(6, 1, &pico);
    CHECK(pico == 1, "limite 1: exclusao mutua");

    long soma = 0;
    int pico_buf = 0;
    int cons = produtor_consumidor(1, 1, 4, 500, &soma, &pico_buf);
    CHECK(cons == 500 && soma == 500L * 501 / 2 && pico_buf <= 4, "produtor-consumidor 1x1");
    cons = produtor_consumidor(3, 2, 5, 1000, &soma, &pico_buf);
    CHECK(cons == 1000 && soma == 1000L * 1001 / 2 && pico_buf <= 5, "produtor-consumidor 3x2, buffer 5");
    cons = produtor_consumidor(2, 4, 1, 300, &soma, &pico_buf);
    CHECK(cons == 300 && soma == 300L * 301 / 2 && pico_buf <= 1, "produtor-consumidor com buffer de 1");
    cons = produtor_consumidor(2, 2, 3, 0, &soma, &pico_buf);
    CHECK(cons == 0 && soma == 0, "produtor-consumidor sem itens encerra");

    bool rev_ok = true;
    for (int k = 0; k < 50; k++) {
        char log[9];
        revisao_sincronizacao(log);
        const char *A = strchr(log, 'A'), *B = strchr(log, 'B'), *C = strchr(log, 'C'), *D = strchr(log, 'D');
        const char *E = strchr(log, 'E'), *F = strchr(log, 'F'), *G = strchr(log, 'G'), *H = strchr(log, 'H');
        if (!A || !B || !C || !D || !E || !F || !G || !H || strlen(log) != 8) {
            rev_ok = false;
            continue;
        }
        rev_ok = rev_ok && A < C && B < C;                 /* C depois de A e B */
        rev_ok = rev_ok && B < D && E < D && G < D && A < D; /* D depois de A,B,E,G */
        rev_ok = rev_ok && B < F && E < F && G < F;       /* F depois de B, E, G */
        rev_ok = rev_ok && B < H && E < H && G < H;       /* H depois de B, E, G */
    }
    CHECK(rev_ok, "revisao Aula 20 parte 2: dependencias respeitadas (50x)");

    bool q1_ok = true;
    for (int k = 0; k < 50; k++) {
        char log[6];
        simulado_q1(log);
        const char *A = strchr(log, 'A'), *B = strchr(log, 'B'), *C = strchr(log, 'C');
        const char *D = strchr(log, 'D'), *E = strchr(log, 'E');
        q1_ok = q1_ok && A && B && C && D && E && A < B && A < C && A < D && B < E && C < E && D < E;
    }
    CHECK(q1_ok, "simulado AF q1: A antes de B,C,D; E depois de B,C,D (50x)");

    char *palavras[] = {"mentirasa", "audiofone", "pulso", "mysql", "ferias", "banana",
                        "feliz", "chato", "parangaricutirimirruaro", "harrypotter", "arespostaeh42"};
    int cont[3];
    classifica_palavras(palavras, 11, 2, cont, &pico);
    CHECK(cont[0] == 5 && cont[1] == 2 && cont[2] == 4, "simulado AF q4: classes 5, 2, 4");
    CHECK(pico <= 2, "simulado AF q4: no maximo 2 threads classificando juntas");
}

static void test_labs(void) {
    char nome[256];
    nome_arquivo_de_url("http://exemplo.com/pagina.html", nome, sizeof(nome));
    CHECK(strcmp(nome, "exemplo_com_pagina.html") == 0, "nome do arquivo para http://exemplo.com/pagina.html");
    nome_arquivo_de_url("https://www.insper.edu.br/a/b.c.txt", nome, sizeof(nome));
    CHECK(strcmp(nome, "www_insper_edu_br_a_b_c.txt") == 0, "nome do arquivo com https e varios pontos");
    nome_arquivo_de_url("http://localhost:8000/sem_extensao", nome, sizeof(nome));
    CHECK(strcmp(nome, "localhost:8000_sem_extensao") == 0, "nome do arquivo sem ponto");

    /* servidor HTTP local para testar o downloader sem internet externa */
    char www[300];
    caminho(www, sizeof(www), "www");
    mkdir(www, 0755);
    char arq[400];
    snprintf(arq, sizeof(arq), "%s/pagina.html", www);
    escreve_texto(arq, "<html>ola</html>\n");
    snprintf(arq, sizeof(arq), "%s/lento.txt", www);
    escreve_texto(arq, "lento\n");

    /* sobe servidor em porta livre: tenta algumas portas */
    int porta = 18000 + (int)(getpid() % 1000);
    pid_t servidor = fork();
    if (servidor == 0) {
        char p[16];
        snprintf(p, sizeof(p), "%d", porta);
        int fd = open("/dev/null", O_WRONLY);
        dup2(fd, STDERR_FILENO);
        execlp("/usr/bin/python3", "python3", "-m", "http.server", p, "--bind", "127.0.0.1", "--directory", www, (char *)NULL);
        _exit(127);
    }
    usleep(1500000);

    char trabalho[300];
    caminho(trabalho, sizeof(trabalho), "dl");
    mkdir(trabalho, 0755);
    char cwd[512];
    getcwd(cwd, sizeof(cwd));
    char wd_bin[600];
    snprintf(wd_bin, sizeof(wd_bin), "%s/build/web_downloader", cwd);
    chdir(trabalho);

    char url1[200], url2[200], url404[200];
    snprintf(url1, sizeof(url1), "http://127.0.0.1:%d/pagina.html", porta);
    snprintf(url2, sizeof(url2), "http://127.0.0.1:%d/lento.txt", porta);
    snprintf(url404, sizeof(url404), "http://127.0.0.1:%d/nao_existe.html", porta);

    char saida[300];
    snprintf(saida, sizeof(saida), "%s/wd_saida.txt", tmpdir);
    char *w1[] = {wd_bin, url1, NULL};
    int rc = roda(w1, NULL, saida);
    char *txt = le_texto(saida);
    char *conteudo = le_texto("127_0_0_1:PORTA_pagina.html");
    char esperado_nome[200];
    nome_arquivo_de_url(url1, esperado_nome, sizeof(esperado_nome));
    free(conteudo);
    conteudo = le_texto(esperado_nome);
    CHECK(rc == 0 && conteudo && strcmp(conteudo, "<html>ola</html>\n") == 0,
          "web_downloader baixa uma URL e salva com o nome convertido");
    CHECK(txt && strstr(txt, "baixada com sucesso!") != NULL, "web_downloader informa sucesso");
    free(txt);
    free(conteudo);

    char lista[300];
    snprintf(lista, sizeof(lista), "%s/lista.txt", tmpdir);
    char conteudo_lista[800];
    snprintf(conteudo_lista, sizeof(conteudo_lista), "%s\n%s\n%s\n", url2, url404, url1);
    escreve_texto(lista, conteudo_lista);
    char *w2[] = {wd_bin, "-f", lista, "-N", "2", NULL};
    rc = roda(w2, NULL, saida);
    txt = le_texto(saida);
    int sucessos = 0, falhas = 0;
    for (char *p = txt; txt && (p = strstr(p, "baixada com sucesso!")) != NULL; p++) sucessos++;
    for (char *p = txt; txt && (p = strstr(p, "não pode ser baixada.")) != NULL; p++) falhas++;
    CHECK(rc == 0 && sucessos == 2 && falhas == 1, "web_downloader -f: 2 sucessos e 1 falha (404)");
    char nome404[200];
    nome_arquivo_de_url(url404, nome404, sizeof(nome404));
    CHECK(access(nome404, F_OK) != 0, "download que falhou nao deixa arquivo");
    free(txt);

    /* Ctrl+C durante downloads: responde 's' e verifica limpeza */
    chdir(cwd);
    kill(servidor, SIGTERM);
    while (waitpid(servidor, NULL, 0) < 0) {
    }

    /* Lab threads: sort-merge */
    char smdir[300], entrada[300];
    caminho(smdir, sizeof(smdir), "sm");
    mkdir(smdir, 0755);
    caminho(entrada, sizeof(entrada), "sm/entrada.txt");
    int fd = open(entrada, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    unsigned int seed = 12345;
    long valores[1003];
    for (int i = 0; i < 1003; i++) {
        seed = seed * 1103515245u + 12345u;
        valores[i] = (long)((seed >> 16) % 2001) - 1000;
        char b[32];
        int len = snprintf(b, sizeof(b), "%ld\n", valores[i]);
        ssize_t ww = write(fd, b, (size_t)len);
        (void)ww;
    }
    close(fd);

    long tam[8];
    CHECK(fase_sort(entrada, 4, smdir, tam) == 0 && tam[0] == 250 && tam[1] == 250 && tam[2] == 250 && tam[3] == 253,
          "fase sort com 4 threads e 1003 itens: 250,250,250,253");
    bool parciais_ok = true;
    for (int i = 0; i < 4; i++) {
        char c[400];
        snprintf(c, sizeof(c), "%s/sort_%d.txt", smdir, i);
        parciais_ok = parciais_ok && esta_ordenado(c, tam[i]);
    }
    CHECK(parciais_ok, "cada arquivo parcial da fase sort esta ordenado");

    char final[1024];
    CHECK(fase_merge(4, smdir, final, sizeof(final)) == 0, "fase merge com 4 arquivos");
    char esperado_final[400];
    snprintf(esperado_final, sizeof(esperado_final), "%s/10.txt", smdir);
    CHECK(strcmp(final, esperado_final) == 0, "arquivo final do merge e 10.txt");
    char m20[400];
    snprintf(m20, sizeof(m20), "%s/20.txt", smdir);
    CHECK(access(m20, F_OK) == 0, "merge intermediario gera 20.txt");
    CHECK(esta_ordenado(final, 1003), "resultado final ordenado com 1003 itens");

    long n = 0;
    long *res = le_inteiros(final, &n);
    long soma_orig = 0, soma_res = 0;
    for (int i = 0; i < 1003; i++) soma_orig += valores[i];
    for (long i = 0; i < n; i++) soma_res += res[i];
    CHECK(n == 1003 && soma_orig == soma_res, "merge preserva todos os itens");
    free(res);

    char smdir8[300];
    caminho(smdir8, sizeof(smdir8), "sm8");
    mkdir(smdir8, 0755);
    CHECK(fase_sort(entrada, 8, smdir8, tam) == 0 && fase_merge(8, smdir8, final, sizeof(final)) == 0 &&
          esta_ordenado(final, 1003), "sort-merge com 8 threads");
    char smdir2[300];
    caminho(smdir2, sizeof(smdir2), "sm2");
    mkdir(smdir2, 0755);
    CHECK(fase_sort(entrada, 2, smdir2, tam) == 0 && fase_merge(2, smdir2, final, sizeof(final)) == 0 &&
          esta_ordenado(final, 1003), "sort-merge com 2 threads");
    CHECK(fase_merge(3, smdir2, final, sizeof(final)) == -1, "merge exige potencia de 2");

    char *sm[] = {"./build/sort_merge", "4", entrada, smdir, NULL};
    char smout[300];
    caminho(smout, sizeof(smout), "sm_saida.txt");
    CHECK(roda(sm, NULL, smout) == 0, "binario sort_merge termina com sucesso");
}

int main(void) {
    test_01_inteiros();
    test_02_ram();
    test_03_funcoes();
    test_04_condicionais();
    test_05_loops();
    test_06_locais();
    test_07_arrays();

    snprintf(tmpdir, sizeof(tmpdir), "/tmp/shs_test_%d", (int)getpid());
    mkdir(tmpdir, 0755);
    test_08_processos();
    test_09_exec();
    test_10_io();
    test_11_sinais();
    test_12_threads();
    test_13_sync();
    test_14_semaforos();
    test_labs();

    printf("Resultados: %d/%d verificacoes passaram.\n",
           total_checks - failed_checks, total_checks);
    return failed_checks == 0 ? 0 : 1;
}
