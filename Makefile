CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -Werror -g -Isrc
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=bin/%.o)
LIB_OBJ = $(filter-out bin/main.o, $(OBJ))
TESTES  = $(patsubst tests/%.c, bin/%, $(wildcard tests/test_*.c))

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

asan:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o bin/lfa_asan $(SRC)

valgrind: bin/lfa
	valgrind --leak-check=full --error-exitcode=1 ./bin/lfa --selftest

clean:
	rm -rf bin

.PHONY: all test asan valgrind clean
