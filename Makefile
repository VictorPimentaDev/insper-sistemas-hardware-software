# Sistemas Hardware-Software - BCC Insper (4o semestre)
# Parte 1/2: Aulas 01 a 10 (Inteiros, RAM, x86-64 e Engenharia Reversa)
# Parte 2/2: Aulas 11 a 20 (Processos, exec, E/S POSIX, sinais, threads,
#            mutex, semaforos) + Lab02 Processos e Lab03 Threads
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
PTHREAD := -pthread
LDLIBS_CURL := -lcurl

BUILD   := build
SAN     := -fsanitize=address,undefined -fno-omit-frame-pointer

LIB_SRCS := \
	01-inteiros/inteiros.c \
	02-ram/ram.c \
	03-funcoes/funcoes.c \
	04-condicionais/condicionais.c \
	05-loops/loops.c \
	06-variaveis-locais/locais.c \
	07-arrays/arrays.c \
	08-processos/processos.c \
	09-exec/exec.c \
	10-entrada-saida/io.c \
	11-sinais/sinais.c \
	12-threads/threads.c \
	13-sincronizacao/sync.c \
	14-semaforos/semaforos.c \
	labs/lab-processos/downloader.c \
	labs/lab-threads/sort_merge.c

BINS := \
	$(BUILD)/inteiros_cli \
	$(BUILD)/ram_cli \
	$(BUILD)/funcoes_cli \
	$(BUILD)/condicionais_cli \
	$(BUILD)/loops_cli \
	$(BUILD)/locais_cli \
	$(BUILD)/arrays_cli \
	$(BUILD)/processos_cli \
	$(BUILD)/exec_cli \
	$(BUILD)/eh_par \
	$(BUILD)/soma \
	$(BUILD)/siscoin_sim \
	$(BUILD)/io_cli \
	$(BUILD)/sinais_cli \
	$(BUILD)/tres_ctrl_c \
	$(BUILD)/pi_sigint \
	$(BUILD)/threads_cli \
	$(BUILD)/sync_cli \
	$(BUILD)/semaforos_cli \
	$(BUILD)/web_downloader \
	$(BUILD)/sort_merge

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

$(BUILD)/processos_cli: 08-processos/main.c 08-processos/processos.c 08-processos/processos.h | $(BUILD)
	$(CC) $(CFLAGS) 08-processos/main.c 08-processos/processos.c -o $@

$(BUILD)/eh_par: 09-exec/eh_par.c 09-exec/exec.c 09-exec/exec.h | $(BUILD)
	$(CC) $(CFLAGS) 09-exec/eh_par.c 09-exec/exec.c -o $@

$(BUILD)/soma: 09-exec/soma.c 09-exec/exec.c 09-exec/exec.h | $(BUILD)
	$(CC) $(CFLAGS) 09-exec/soma.c 09-exec/exec.c -o $@

$(BUILD)/siscoin_sim: 09-exec/siscoin_sim.c | $(BUILD)
	$(CC) $(CFLAGS) 09-exec/siscoin_sim.c -o $@

$(BUILD)/exec_cli: 09-exec/main.c 09-exec/exec.c 09-exec/exec.h $(BUILD)/eh_par $(BUILD)/siscoin_sim | $(BUILD)
	$(CC) $(CFLAGS) 09-exec/main.c 09-exec/exec.c -o $@

$(BUILD)/io_cli: 10-entrada-saida/main.c 10-entrada-saida/io.c 10-entrada-saida/io.h | $(BUILD)
	$(CC) $(CFLAGS) 10-entrada-saida/main.c 10-entrada-saida/io.c -o $@

$(BUILD)/sinais_cli: 11-sinais/main.c 11-sinais/sinais.c 11-sinais/sinais.h | $(BUILD)
	$(CC) $(CFLAGS) 11-sinais/main.c 11-sinais/sinais.c -o $@

$(BUILD)/tres_ctrl_c: 11-sinais/tres_ctrl_c.c 11-sinais/sinais.c 11-sinais/sinais.h | $(BUILD)
	$(CC) $(CFLAGS) 11-sinais/tres_ctrl_c.c 11-sinais/sinais.c -o $@

$(BUILD)/pi_sigint: 11-sinais/pi_sigint.c 11-sinais/sinais.c 11-sinais/sinais.h | $(BUILD)
	$(CC) $(CFLAGS) 11-sinais/pi_sigint.c 11-sinais/sinais.c -o $@

$(BUILD)/threads_cli: 12-threads/main.c 12-threads/threads.c 12-threads/threads.h | $(BUILD)
	$(CC) $(CFLAGS) $(PTHREAD) 12-threads/main.c 12-threads/threads.c -o $@

$(BUILD)/sync_cli: 13-sincronizacao/main.c 13-sincronizacao/sync.c 13-sincronizacao/sync.h | $(BUILD)
	$(CC) $(CFLAGS) $(PTHREAD) 13-sincronizacao/main.c 13-sincronizacao/sync.c -o $@

$(BUILD)/semaforos_cli: 14-semaforos/main.c 14-semaforos/semaforos.c 14-semaforos/semaforos.h | $(BUILD)
	$(CC) $(CFLAGS) $(PTHREAD) 14-semaforos/main.c 14-semaforos/semaforos.c -o $@

$(BUILD)/web_downloader: labs/lab-processos/web_downloader.c labs/lab-processos/downloader.c labs/lab-processos/downloader.h | $(BUILD)
	$(CC) $(CFLAGS) labs/lab-processos/web_downloader.c labs/lab-processos/downloader.c -o $@ $(LDLIBS_CURL)

$(BUILD)/sort_merge: labs/lab-threads/main.c labs/lab-threads/sort_merge.c labs/lab-threads/sort_merge.h | $(BUILD)
	$(CC) $(CFLAGS) $(PTHREAD) labs/lab-threads/main.c labs/lab-threads/sort_merge.c -o $@

$(BUILD)/test_shs: tests/test_shs.c $(LIB_SRCS) $(BINS) | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $(PTHREAD) tests/test_shs.c $(LIB_SRCS) -o $@ $(LDLIBS_CURL)

test: $(BUILD)/test_shs
	./$(BUILD)/test_shs

sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS="$(STD) $(WARN) $(OPT) $(SAN)" all

clean:
	rm -rf $(BUILD)
