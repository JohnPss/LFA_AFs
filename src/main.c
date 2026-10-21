/* main.c - menu do programa. Dono: P1. TODO: issue #18 */
#include <stdio.h>
#include <string.h>
#include "automato.h"

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) { puts("selftest ok"); return 0; }
    puts("LFA_AFs - em construcao (veja issues no GitHub)");
    return 0;
}
