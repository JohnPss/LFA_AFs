CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -Werror -g -Isrc
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=bin/%.o)
LIB_OBJ = $(filter-out bin/main.o, $(OBJ))
TESTES  = $(patsubst tests/%.c, bin/%, $(wildcard tests/test_*.c))

# Variantes de compilacao (cada uma em seu diretorio, sem misturar objetos):
#   bin/asan/ - AddressSanitizer + UBSan      bin/o2/ - mesmos avisos com -O2
ASAN_FLAGS  = -O1 -fsanitize=address,undefined -fno-omit-frame-pointer
ASAN_DIR    = bin/asan
ASAN_OBJ    = $(SRC:src/%.c=$(ASAN_DIR)/%.o)
ASAN_LIB    = $(filter-out $(ASAN_DIR)/main.o, $(ASAN_OBJ))
ASAN_TESTES = $(patsubst tests/%.c, $(ASAN_DIR)/%, $(wildcard tests/test_*.c))
ASAN_ENV    = UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 ASAN_OPTIONS=detect_leaks=1:abort_on_error=0

O2_FLAGS  = -O2
O2_DIR    = bin/o2
O2_OBJ    = $(SRC:src/%.c=$(O2_DIR)/%.o)
O2_LIB    = $(filter-out $(O2_DIR)/main.o, $(O2_OBJ))
O2_TESTES = $(patsubst tests/%.c, $(O2_DIR)/%, $(wildcard tests/test_*.c))

all: bin/lfa

bin/lfa: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

bin/%.o: src/%.c $(wildcard src/*.h) | bin
	$(CC) $(CFLAGS) -c $< -o $@

# cada tests/test_X.c vira o executavel bin/test_X (ligado com tudo menos main.o)
bin/test_%: tests/test_%.c tests/teste.h $(LIB_OBJ) | bin
	$(CC) $(CFLAGS) -o $@ $< $(LIB_OBJ)

bin:
	mkdir -p bin

test: bin/lfa $(TESTES)
	sh tests/run_tests.sh

# ---- AddressSanitizer + UBSan: programa e testes em bin/asan/ ----
$(ASAN_DIR)/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p $(ASAN_DIR)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -c $< -o $@

$(ASAN_DIR)/lfa: $(ASAN_OBJ)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -o $@ $(ASAN_OBJ)

$(ASAN_DIR)/test_%: tests/test_%.c tests/teste.h $(ASAN_LIB)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -o $@ $< $(ASAN_LIB)

asan: $(ASAN_DIR)/lfa $(ASAN_TESTES)
	cp $(ASAN_DIR)/lfa bin/lfa_asan

# suite inteira (testes, selftest, menu) + fuzz do parser, tudo com sanitizers
test-asan: asan
	$(ASAN_ENV) BIN_DIR=$(ASAN_DIR) sh tests/run_tests.sh
	$(ASAN_ENV) BIN_DIR=$(ASAN_DIR) sh tests/fuzz_parser.sh

# ---- -O2: o gcc acha avisos (ex.: variavel nao inicializada) que -O0 nao acha ----
$(O2_DIR)/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p $(O2_DIR)
	$(CC) $(CFLAGS) $(O2_FLAGS) -c $< -o $@

$(O2_DIR)/lfa: $(O2_OBJ)
	$(CC) $(CFLAGS) $(O2_FLAGS) -o $@ $(O2_OBJ)

$(O2_DIR)/test_%: tests/test_%.c tests/teste.h $(O2_LIB)
	$(CC) $(CFLAGS) $(O2_FLAGS) -o $@ $< $(O2_LIB)

test-o2: $(O2_DIR)/lfa $(O2_TESTES)
	BIN_DIR=$(O2_DIR) sh tests/run_tests.sh

# valgrind e opcional: se nao estiver instalado, avisa e sai com 0
valgrind: bin/lfa
	@if command -v valgrind > /dev/null 2>&1; then \
	    valgrind --leak-check=full --error-exitcode=1 ./bin/lfa --selftest; \
	else \
	    echo "aviso: valgrind nao encontrado; alvo ignorado (use 'make test-asan')"; \
	fi

clean:
	rm -rf bin

.PHONY: all test asan test-asan test-o2 valgrind clean
