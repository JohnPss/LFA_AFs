CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -Werror -g -Isrc
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=bin/%.o)
LIB_OBJ = $(filter-out bin/main.o, $(OBJ))
TESTES  = $(patsubst tests/%.c, bin/%, $(wildcard tests/test_*.c))

# Variantes de compilacao (cada uma em seu diretorio, sem misturar objetos):
#   bin/asan/  - gcc com AddressSanitizer + UBSan
#   bin/o2/    - gcc com -O2 (avisos extras de fluxo de dados)
#   bin/clang/ - clang com -Wshadow -Wconversion + AddressSanitizer + UBSan
#   bin/msan/  - clang com MemorySanitizer (leitura de memoria nao inicializada)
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

CLANG        = clang
CLANG_WARN   = -Wshadow -Wconversion
CLANG_FLAGS  = $(CLANG_WARN) $(ASAN_FLAGS)
CLANG_DIR    = bin/clang
CLANG_OBJ    = $(SRC:src/%.c=$(CLANG_DIR)/%.o)
CLANG_LIB    = $(filter-out $(CLANG_DIR)/main.o, $(CLANG_OBJ))
CLANG_TESTES = $(patsubst tests/%.c, $(CLANG_DIR)/%, $(wildcard tests/test_*.c))

MSAN_FLAGS  = $(CLANG_WARN) -O1 -fsanitize=memory -fsanitize-memory-track-origins -fno-omit-frame-pointer
MSAN_DIR    = bin/msan
MSAN_OBJ    = $(SRC:src/%.c=$(MSAN_DIR)/%.o)
MSAN_LIB    = $(filter-out $(MSAN_DIR)/main.o, $(MSAN_OBJ))
MSAN_TESTES = $(patsubst tests/%.c, $(MSAN_DIR)/%, $(wildcard tests/test_*.c))

VALGRIND = valgrind --leak-check=full --error-exitcode=1 --track-origins=yes

all: bin/lfa bin/equiv

bin/lfa: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

bin/equiv: tests/equiv.c tests/equiv.h $(LIB_OBJ) | bin
	$(CC) $(CFLAGS) -o $@ tests/equiv.c $(LIB_OBJ)

bin/%.o: src/%.c $(wildcard src/*.h) | bin
	$(CC) $(CFLAGS) -c $< -o $@

# cada tests/test_X.c vira o executavel bin/test_X (ligado com tudo menos main.o + oraculo equiv.c)
bin/test_%: tests/test_%.c tests/teste.h tests/equiv.c tests/equiv.h $(LIB_OBJ) | bin
	$(CC) $(CFLAGS) -DEQUIV_SEM_MAIN -o $@ $< tests/equiv.c $(LIB_OBJ)

bin:
	mkdir -p bin

test: bin/lfa bin/equiv $(TESTES)
	sh tests/run_tests.sh

# ---- AddressSanitizer + UBSan: programa e testes em bin/asan/ ----
$(ASAN_DIR)/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p $(ASAN_DIR)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -c $< -o $@

$(ASAN_DIR)/lfa: $(ASAN_OBJ)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -o $@ $(ASAN_OBJ)

$(ASAN_DIR)/equiv: tests/equiv.c tests/equiv.h $(ASAN_LIB)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -o $@ tests/equiv.c $(ASAN_LIB)

$(ASAN_DIR)/test_%: tests/test_%.c tests/teste.h tests/equiv.c tests/equiv.h $(ASAN_LIB)
	$(CC) $(CFLAGS) $(ASAN_FLAGS) -DEQUIV_SEM_MAIN -o $@ $< tests/equiv.c $(ASAN_LIB)

asan: $(ASAN_DIR)/lfa $(ASAN_DIR)/equiv $(ASAN_TESTES)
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

$(O2_DIR)/equiv: tests/equiv.c tests/equiv.h $(O2_LIB)
	$(CC) $(CFLAGS) $(O2_FLAGS) -o $@ tests/equiv.c $(O2_LIB)

$(O2_DIR)/test_%: tests/test_%.c tests/teste.h tests/equiv.c tests/equiv.h $(O2_LIB)
	$(CC) $(CFLAGS) $(O2_FLAGS) -DEQUIV_SEM_MAIN -o $@ $< tests/equiv.c $(O2_LIB)

test-o2: $(O2_DIR)/lfa $(O2_DIR)/equiv $(O2_TESTES)
	BIN_DIR=$(O2_DIR) sh tests/run_tests.sh

# valgrind e opcional: se nao estiver instalado, avisa e sai com 0
valgrind: bin/lfa bin/equiv $(TESTES)
	@if command -v valgrind > /dev/null 2>&1; then \
	    RUNNER="$(VALGRIND)" sh tests/run_tests.sh && \
	    RUNNER="$(VALGRIND)" sh tests/fuzz_parser.sh 5; \
	else \
	    echo "aviso: valgrind nao encontrado; alvo ignorado (use 'make test-asan')"; \
	fi

# ---- clang: -Wshadow -Wconversion + AddressSanitizer/UBSan em bin/clang/ ----
$(CLANG_DIR)/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p $(CLANG_DIR)
	$(CLANG) $(CFLAGS) $(CLANG_FLAGS) -c $< -o $@

$(CLANG_DIR)/lfa: $(CLANG_OBJ)
	$(CLANG) $(CFLAGS) $(CLANG_FLAGS) -o $@ $(CLANG_OBJ)

$(CLANG_DIR)/equiv: tests/equiv.c tests/equiv.h $(CLANG_LIB)
	$(CLANG) $(CFLAGS) $(CLANG_FLAGS) -o $@ tests/equiv.c $(CLANG_LIB)

$(CLANG_DIR)/test_%: tests/test_%.c tests/teste.h tests/equiv.c tests/equiv.h $(CLANG_LIB)
	$(CLANG) $(CFLAGS) $(CLANG_FLAGS) -DEQUIV_SEM_MAIN -o $@ $< tests/equiv.c $(CLANG_LIB)

test-clang: $(CLANG_DIR)/lfa $(CLANG_DIR)/equiv $(CLANG_TESTES)
	$(ASAN_ENV) BIN_DIR=$(CLANG_DIR) sh tests/run_tests.sh
	$(ASAN_ENV) BIN_DIR=$(CLANG_DIR) sh tests/fuzz_parser.sh

# ---- clang MemorySanitizer (-fsanitize=memory): leitura nao inicializada em bin/msan/ ----
$(MSAN_DIR)/%.o: src/%.c $(wildcard src/*.h)
	@mkdir -p $(MSAN_DIR)
	$(CLANG) $(CFLAGS) $(MSAN_FLAGS) -c $< -o $@

$(MSAN_DIR)/lfa: $(MSAN_OBJ)
	$(CLANG) $(CFLAGS) $(MSAN_FLAGS) -o $@ $(MSAN_OBJ)

$(MSAN_DIR)/equiv: tests/equiv.c tests/equiv.h $(MSAN_LIB)
	$(CLANG) $(CFLAGS) $(MSAN_FLAGS) -o $@ tests/equiv.c $(MSAN_LIB)

$(MSAN_DIR)/test_%: tests/test_%.c tests/teste.h tests/equiv.c tests/equiv.h $(MSAN_LIB)
	$(CLANG) $(CFLAGS) $(MSAN_FLAGS) -DEQUIV_SEM_MAIN -o $@ $< tests/equiv.c $(MSAN_LIB)

test-msan: $(MSAN_DIR)/lfa $(MSAN_DIR)/equiv $(MSAN_TESTES)
	BIN_DIR=$(MSAN_DIR) sh tests/run_tests.sh
	BIN_DIR=$(MSAN_DIR) sh tests/fuzz_parser.sh

clean:
	rm -rf bin

.PHONY: all test asan test-asan test-o2 valgrind test-clang test-msan clean
