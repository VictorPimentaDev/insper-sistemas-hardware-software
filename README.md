# Sistemas Hardware-Software — BCC Insper (4º semestre)

Implementações em **C11** e traduções de engenharia reversa **x86-64 → C** baseadas no material oficial de [Sistemas Hardware-Software (Insper)](https://insper.github.io/SistemasHardwareSoftwareBCC/).

> **Status:** **Parte 1/2 concluída** (Aulas 01 a 10 — Inteiros na CPU, RAM, Arquitetura x86-64 e Engenharia Reversa para AI).
> A **Parte 2/2** (Aulas 11 a 20 + Labs POSIX: `fork`/`exec`/`wait`, E/S POSIX, sinais, `pthreads`, mutex/semáforos, Lab Processos e Lab Threads) entra na próxima rodada.

## Resumo

O projeto reconstrói, em C legível e testado, o que a CPU faz por baixo dos programas: como inteiros são representados em bits e complemento de 2, como os dados ficam na RAM (endianness, alinhamento e padding de `struct`) e como ler código de máquina **x86-64** e voltar para C. Os exercícios de engenharia reversa da disciplina vêm como binários ELF x86-64 sem código-fonte (`.o` e executáveis); aqui cada um foi desmontado com `objdump -d`, traduzido para uma função C equivalente e conferido por testes.

Cada módulo tem um programa de linha de comando (`*_cli`) que mostra os resultados. Por que importa: entender registradores, flags, pilha e convenção de chamada é a base para depurar com `gdb`, entender desempenho, bugs de memória e segurança de baixo nível.

## Demonstração — saída real dos 7 programas

Saídas capturadas rodando os binários compilados com `make` neste repositório.

### `inteiros_cli` — bases, truncamento, extensão de sinal e overflow

```console
$ ./build/inteiros_cli
unsigned short (-1) = 65535 | bin=1111111111111111 | hex=0xffff
80000 truncado para 16 bits = 14464 (80000 mod 65536)
extensao_sinal(0xF6, 8 bits) = -10
INT32_MAX + 1 segura? overflow
popcount(0xDEADBEEF) = 24
```

Leitura: `(unsigned short)-1` vira 65535 (todos os 16 bits em 1); cortar 80000 para 16 bits fica com o resto da divisão por 65536; `0xF6` como `signed char` é −10; e a soma segura detecta que `INT32_MAX + 1` estouraria.

### `ram_cli` — endianness, dump de memória e padding de `struct player`

```console
$ ./build/ram_cli
Arquitetura: little-endian
0x12345678 na RAM: 78 56 34 12
player_original: sizeof=48 (uteis=37, padding=11) offsets=[icon=0, level=8, name=16, score=40]
player_compacto: sizeof=40 (uteis=37, padding=3) offsets=[level=0, score=8, name=16, icon=36]
```

O dump mostra o little-endian: o byte menos significativo (`78`) fica no menor endereço. E os mesmos 37 bytes úteis ocupam **48 bytes** ou **40 bytes** dependendo só da ordem dos campos:

```text
struct player_original                         struct player_compacto
  char icon_id;   long level;                    long level;   long score;
  char name[20];  long score;                    char name[20]; char icon_id;

offset  0        8                 36   40        48     offset  0        8        16                  36 37     40
        |icon| padding |  level   |  name[20]  |pad|  score  |          |  level   |  score   |  name[20]  |ic|pad|
        | 1B |   7B    |    8B    |    20B     |4B |    8B   |          |    8B    |    8B    |    20B     |1B|3B|
        sizeof = 48 B, padding = 11 B                   sizeof = 40 B, padding = 3 B
```

### `funcoes_cli` — tradução de `04-funcoes-mov` (mov, lea, ponteiros, divisão)

```console
$ ./build/funcoes_cli
fn_ex1(10, 3) = 7
fn_ex2(5, &b) -> b = 15
fn_ex3(&dst, &7) -> dst = 49
fn_ex4(5, 2) + fn_ex4(2, 2) = 78
fn_ex5(10, 3) -> q=3, r=1
```

### `condicionais_cli` — flags e `setcc` com e sem sinal

```console
$ ./build/condicionais_cli
cond_ex1(11)=1 cond_ex2(5,10)=1 cond_ex3(5,2)=1
cond_fun4(1,7)=14 cond_ex5(3,-1)=8 cond_ex6(5,2)=-5
comb_ex1(2,3,4)=1 comb_ex2(3,5)=16 comb_ex3(3,5)=(1,0,0)
comb_ex4(20,'A')=3 comb_ex4(15,'Z')=3 comb_ex4(20,'C')=-1
```

### `loops_cli` — laços traduzidos do assembly

```console
$ ./build/loops_cli
soma_2n(10) = 4
funcao_slide(10, 20) = 110
soma_faixa(1, 100) = 5050
fatorial_iter(12) = 479001600
mdc_euclides(48, 18) = 6
```

### `locais_cli` — variáveis locais na pilha

```console
$ ./build/locais_cli
locais_func1 -> a=11, b=13
classifica_sinal(-5)=Negativo | classifica_sinal(0)=Positivo!
ordena3(30,10,20) -> (10, 20, 30)
```

`classifica_sinal(0)` responde "Positivo!" porque o binário usa `js`, que só desvia quando o valor é negativo.

### `arrays_cli` — endereçamento indexado e revisão da AI

```console
$ ./build/arrays_cli
arr_soma = 32
arr_soma_menor_terceiro({4,7,15}) = 1
arr_first_neg = 3
rev_preenche_u16 = [0, 10, 20]
rev_soma_multiplos4(5) = 40
```

## Demonstração — x86-64 → C lado a lado

Assembly obtido com `objdump -d` nos binários de referência da disciplina; à direita, a tradução em C deste repositório.

**`04-funcoes-mov/ex1.o` → `fn_ex1`** (argumentos em `%edi` e `%esi`, retorno em `%eax`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl %edi, %eax
subl %esi, %eax
retq</code></pre>

</td><td>

<pre lang="c"><code>int fn_ex1(int a, int b) {
    return a - b;
}</code></pre>

</td></tr>
</table>

**`04-funcoes-mov/ex5` → `fn_ex5`** (divisão com sinal: `cltd` estende `%eax` para `%edx:%eax`, `idivl` deixa quociente em `%eax` e resto em `%edx`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl  %edi, %eax
movq  %rdx, %rdi
cltd
idivl %esi
movl  %eax, (%rdi)   # quociente
movl  %edx, (%rcx)   # resto
retq</code></pre>

</td><td>

<pre lang="c"><code>void fn_ex5(int a, int b, int *quociente, int *resto) {
    *quociente = a / b;
    *resto = a % b;
}</code></pre>

</td></tr>
</table>

**`09-arrays/ex1.o` → `arr_soma`** (endereçamento indexado `(%rdi,%rcx,4)` = `v[i]`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl   $0x0, %edx        # i = 0
movl   $0x0, %eax        # total = 0
jmp    Lcond
Lbody:
movslq %edx, %rcx
addl   (%rdi,%rcx,4), %eax
addl   $0x1, %edx
Lcond:
cmpl   %esi, %edx
jl     Lbody
retq</code></pre>

</td><td>

<pre lang="c"><code>int arr_soma(const int *v, int n) {
    int total = 0;
    for (int i = 0; i &lt; n; i++) {
        total += v[i];
    }
    return total;
}</code></pre>

</td></tr>
</table>

**`07-loops/ex1` → `soma_2n`** (`shrl` e `ja` são operações **sem sinal**)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>movl $0x1, %eax
jmp  Lcond
Lbody:
shrl %edi
addl $0x1, %eax
Lcond:
cmpl $0x1, %edi
ja   Lbody
retq</code></pre>

</td><td>

<pre lang="c"><code>int soma_2n(unsigned int n) {
    int count = 1;
    while (n &gt; 1U) {
        n &gt;&gt;= 1U;
        count++;
    }
    return count;
}</code></pre>

</td></tr>
</table>

**`08-variaveis-locais/ex2` → `locais_func1`** (reserva 16 bytes na pilha para `a` e `b` e passa o endereço delas para `func2`)

<table>
<tr><th>x86-64</th><th>C</th></tr>
<tr><td>

<pre lang="asm"><code>subq  $0x10, %rsp
movl  $0xa, 0xc(%rsp)    # a = 10
movl  $0xb, 0x8(%rsp)    # b = 11
leaq  0xc(%rsp), %rdi
callq func2              # a -&gt; 11
addl  $0x1, 0x8(%rsp)    # b -&gt; 12
leaq  0x8(%rsp), %rdi
callq func2              # b -&gt; 13
addq  $0x10, %rsp
retq</code></pre>

</td><td>

<pre lang="c"><code>void locais_func1(int *out_a, int *out_b) {
    int a = 10;
    int b = 11;
    locais_func2(&amp;a);
    b += 1;
    locais_func2(&amp;b);
    if (out_a) *out_a = a;
    if (out_b) *out_b = b;
}</code></pre>

</td></tr>
</table>

## Diagrama — stack frame de `func1` (System V AMD64)

```mermaid
flowchart TB
    subgraph antes["antes de subq $0x10, %rsp"]
        R0["(%rsp) = endereço de retorno<br/>colocado pelo call"]
    end
    subgraph frame["stack frame de func1: 16 bytes reservados"]
        direction TB
        S1["0xc(%rsp): a = 10  → func2(&a) → 11"]
        S2["0x8(%rsp): b = 11  → b += 1 → 12 → func2(&b) → 13"]
        S3["0x0(%rsp) .. 0x7(%rsp): espaço reservado"]
    end
    subgraph conv["convenção de chamada System V AMD64"]
        C1["argumentos inteiros: %rdi, %rsi, %rdx, %rcx, %r8, %r9"]
        C2["retorno: %rax"]
        C3["pilha cresce para endereços menores"]
    end
    antes -->|"subq $0x10, %rsp"| frame
    frame -->|"leaq 0xc(%rsp), %rdi / leaq 0x8(%rsp), %rdi"| conv
    frame -->|"addq $0x10, %rsp ; retq"| antes
```

## Estrutura do repositório (Parte 1/2)

| Pasta | Aulas / Atividade | Conteúdo implementado |
|---|---|---|
| `01-inteiros/` | Aula 01 (`Atv01-inteiros`) | Conversões de base (bin/oct/dec/hex), complemento de 2, extensão de sinal, truncamento, detecção segura de overflow (`int32_t`/`uint32_t`), máscaras de bits, popcount e shift aritmético. |
| `02-ram/` | Aula 02 (`Atv02-intro-gdb`) | Detecção de endianness, byte-swap 16/32/64 bits, dump hexadecimal de memória e análise de alinhamento/padding de `struct player` (`offsetof`, versão original 48 B vs compacta 40 B). |
| `03-funcoes/` | Aulas 03–04 (`Atv03-funcoes`) | Convenção System V AMD64 e tradução de `04-funcoes-mov/ex1.o..ex5` (`mov`, `lea`, ponteiros e `cltd`/`idivl`). |
| `04-condicionais/` | Aulas 05–06 (`Atv04-condicionais-funcoes`) | Flags (`ZF`, `SF`, `CF`, `OF`), `setcc` signed vs unsigned (`setg` vs `setbe`), `05-condicionais/ex1.o..ex6.o` e exercícios combinados `06-condicionais-funcoes` (`ex1..ex4`, callee-saved `%rbx`). |
| `05-loops/` | Aula 07 (`Atv05-loops`) | Tradução de `07-loops/ex1` (`soma_2n` com `shrl` + `ja` unsigned), `07-loops/exslide` (`funcao_slide`) e algoritmos iterativos (`soma_faixa`, fatorial, MDC de Euclides). |
| `06-variaveis-locais/` | Aula 08 (`Atv06-variaveis-locais`) | Stack frame (`subq $N, %rsp`), passagem de variáveis locais por endereço (`leaq off(%rsp), %rdi`), tradução de `ex2` e `ex3` (`js` classificando `0` como positivo). |
| `07-arrays/` | Aulas 09–10 (`Atv07-arrays` + Revisão AI) | Endereçamento indexado `(%rdi, %rcx, 4)`, tradução de `09-arrays/ex1.o..ex3.o` (`soma`, `func_que_recebe_array`, `first_neg`) e exercícios de revisão da Aula 10. |
| `tests/` | Suite automatizada | `test_shs.c` — 102 verificações unitárias compiladas com **AddressSanitizer** e **UndefinedBehaviorSanitizer**. |

## Compilação e testes

Testado nativamente em macOS ARM64 (`clang`, `-std=c11 -Wall -Wextra -Wpedantic`, 0 warnings). O disassembly dos binários ELF x86-64 de referência foi inspecionado com `objdump -d`.

```bash
make            # compila os 7 binários CLI em build/
make test       # compila e executa as 102 verificações com ASan + UBSan
make sanitize   # compila todos os binários CLI com ASan + UBSan
make clean      # limpa build/

# rodar as demonstrações
./build/inteiros_cli
./build/ram_cli
./build/funcoes_cli
./build/condicionais_cli
./build/loops_cli
./build/locais_cli
./build/arrays_cli
```

Resultado atual de `make test`: **102/102 verificações passaram**.

## O que foi aprendido na disciplina

- **Representação de inteiros:** um mesmo padrão de bits vale coisas diferentes como `signed` ou `unsigned`; complemento de 2, truncamento (ficar com os bits menos significativos) e extensão de sinal explicam conversões "estranhas" entre tipos.
- **Overflow:** somar sem checar pode estourar; dá para detectar antes, comparando com os limites do tipo, sem provocar comportamento indefinido.
- **Memória:** em little-endian o byte menos significativo fica no menor endereço; cada campo de um `struct` precisa começar em endereço múltiplo do seu alinhamento, e isso cria padding — reordenar os campos reduz o tamanho (48 B → 40 B no `player`).
- **Registradores e convenção de chamada:** na System V AMD64 os argumentos inteiros chegam em `%rdi, %rsi, %rdx, %rcx, %r8, %r9` e o retorno sai em `%rax`; ponteiros aparecem como acessos a `(%reg)`.
- **Flags e condicionais:** comparações gravam flags (`ZF`, `SF`, `CF`, `OF`) e os saltos/set condicionais dependem de o tipo ser com ou sem sinal (`setg`/`jg` vs `setbe`/`ja`) — a mesma instrução muda de sentido conforme a interpretação.
- **Laços:** são saltos para trás; reconhecer o teste (`cmpl` + salto) e a atualização revela o `while`/`for` original.
- **Pilha e variáveis locais:** a função reserva espaço com `subq $N, %rsp`, acessa locais por deslocamento a partir de `%rsp` e passa o endereço deles com `leaq`; ao terminar, devolve o espaço com `addq`.
- **Arrays:** `v[i]` vira endereçamento indexado `base(índice, escala)`, com escala igual ao tamanho do elemento (4 para `int`).
- **Engenharia reversa:** desmontar com `objdump -d`, separar prólogo/epílogo, chamadas e desvios, e reescrever em C equivalente é uma habilidade prática de leitura de código de máquina.

## Roadmap — Parte 2/2 (próxima rodada)

- `08-processos/` — `fork`, `wait`/`waitpid`, árvores de processos (`Atv08-processos`)
- `09-exec-io-sinais/` — `execvp`, E/S POSIX (`open`/`read`/`write`/`close`/`dup2`), `sigaction` (`Atv09`, `Atv10`)
- `10-threads-sync/` — `pthreads`, mutex, semáforos e barreira (`Atv11-threads`, `Atv12-barrier`)
- `labs/lab-processos/` e `labs/lab-threads/` — Labs práticos da segunda metade (AF)
