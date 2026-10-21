/* teste.h - mini framework de testes.
 * CHECA(cond) conta a falha e continua, para vermos todas as falhas de uma vez.
 * Cada tests/test_*.c termina com "return FIM_TESTES();". */
#ifndef TESTE_H
#define TESTE_H
#include <stdio.h>

static int falhas = 0;

#define CHECA(cond) do { \
    if (!(cond)) { \
        printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        falhas++; \
    } \
} while (0)

#define FIM_TESTES() (printf("%-28s %s\n", __FILE__, falhas ? "FALHOU" : "ok"), falhas != 0)

#endif
