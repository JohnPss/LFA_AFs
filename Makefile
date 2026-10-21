CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -Werror -g -Isrc
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=bin/%.o)

all: bin/lfa

bin/lfa: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

bin/%.o: src/%.c $(wildcard src/*.h) | bin
	$(CC) $(CFLAGS) -c $< -o $@

bin:
	mkdir -p bin

test: bin/lfa
	sh tests/run_tests.sh

asan:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -o bin/lfa_asan $(SRC)

valgrind: bin/lfa
	valgrind --leak-check=full --error-exitcode=1 ./bin/lfa --selftest

clean:
	rm -rf bin

.PHONY: all test asan valgrind clean
