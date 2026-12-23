# Sistemas Hardware-Software - BCC Insper (4o semestre)
# Parte 1/2: Aulas 01 a 10 (Inteiros, RAM, x86-64 e Engenharia Reversa)
#
# Uso:
#   make            compila todos os binarios em build/
#   make test       compila e roda a suite de testes com ASan + UBSan
#   make sanitize   compila todos os binarios com ASan + UBSan
#   make clean      remove artefatos de build/

CC      := clang
STD     := -std=c11
WARN    := -Wall -Wextra -Wpedantic
OPT     := -O1 -g
CFLAGS  ?= $(STD) $(WARN) $(OPT)

BUILD   := build
SAN     := -fsanitize=address,undefined -fno-omit-frame-pointer

LIB_SRCS := \
	01-inteiros/inteiros.c \
	02-ram/ram.c \
	03-funcoes/funcoes.c \
	04-condicionais/condicionais.c \
	05-loops/loops.c \
	06-variaveis-locais/locais.c \
	07-arrays/arrays.c

BINS := \
	$(BUILD)/inteiros_cli \
	$(BUILD)/ram_cli \
	$(BUILD)/funcoes_cli \
	$(BUILD)/condicionais_cli \
	$(BUILD)/loops_cli \
	$(BUILD)/locais_cli \
	$(BUILD)/arrays_cli

.PHONY: all test sanitize clean

all: $(BINS)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/inteiros_cli: 01-inteiros/main.c 01-inteiros/inteiros.c 01-inteiros/inteiros.h | $(BUILD)
	$(CC) $(CFLAGS) 01-inteiros/main.c 01-inteiros/inteiros.c -o $@

$(BUILD)/ram_cli: 02-ram/main.c 02-ram/ram.c 02-ram/ram.h | $(BUILD)
	$(CC) $(CFLAGS) 02-ram/main.c 02-ram/ram.c -o $@

$(BUILD)/funcoes_cli: 03-funcoes/main.c 03-funcoes/funcoes.c 03-funcoes/funcoes.h | $(BUILD)
	$(CC) $(CFLAGS) 03-funcoes/main.c 03-funcoes/funcoes.c -o $@

$(BUILD)/condicionais_cli: 04-condicionais/main.c 04-condicionais/condicionais.c 04-condicionais/condicionais.h | $(BUILD)
	$(CC) $(CFLAGS) 04-condicionais/main.c 04-condicionais/condicionais.c -o $@

$(BUILD)/loops_cli: 05-loops/main.c 05-loops/loops.c 05-loops/loops.h | $(BUILD)
	$(CC) $(CFLAGS) 05-loops/main.c 05-loops/loops.c -o $@

$(BUILD)/locais_cli: 06-variaveis-locais/main.c 06-variaveis-locais/locais.c 06-variaveis-locais/locais.h | $(BUILD)
	$(CC) $(CFLAGS) 06-variaveis-locais/main.c 06-variaveis-locais/locais.c -o $@

$(BUILD)/arrays_cli: 07-arrays/main.c 07-arrays/arrays.c 07-arrays/arrays.h | $(BUILD)
	$(CC) $(CFLAGS) 07-arrays/main.c 07-arrays/arrays.c -o $@

$(BUILD)/test_shs: tests/test_shs.c $(LIB_SRCS) | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) tests/test_shs.c $(LIB_SRCS) -o $@

test: $(BUILD)/test_shs
	./$(BUILD)/test_shs

sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(STD) $(WARN) $(OPT) $(SAN)" all

clean:
	rm -rf $(BUILD)
