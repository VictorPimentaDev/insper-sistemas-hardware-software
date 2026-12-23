# Sistemas Hardware-Software — BCC Insper (4º semestre)

Implementações em **C11** e traduções de engenharia reversa **x86-64 → C** baseadas no material oficial de [Sistemas Hardware-Software (Insper)](https://insper.github.io/SistemasHardwareSoftwareBCC/).

> **Status:** **Parte 1/2 concluída** (Aulas 01 a 10 — Inteiros na CPU, RAM, Arquitetura x86-64 e Engenharia Reversa para AI).
> A **Parte 2/2** (Aulas 11 a 20 + Labs POSIX: `fork`/`exec`/`wait`, E/S POSIX, sinais, `pthreads`, mutex/semáforos, Lab Processos e Lab Threads) entra na próxima rodada.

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
```

## Roadmap — Parte 2/2 (próxima rodada)

- `08-processos/` — `fork`, `wait`/`waitpid`, árvores de processos (`Atv08-processos`)
- `09-exec-io-sinais/` — `execvp`, E/S POSIX (`open`/`read`/`write`/`close`/`dup2`), `sigaction` (`Atv09`, `Atv10`)
- `10-threads-sync/` — `pthreads`, mutex, semáforos e barreira (`Atv11-threads`, `Atv12-barrier`)
- `labs/lab-processos/` e `labs/lab-threads/` — Labs práticos da segunda metade (AF)
