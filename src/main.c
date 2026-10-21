/* main.c - ponto de entrada. Dono: P1.
 * Modos nao interativos (usados nos testes e no CI):
 *   bin/lfa --selftest            verifica que o binario roda
 *   bin/lfa --mostra <arquivo>    le o automato e imprime a tabela
 * O menu interativo completo vem na issue #18. */
#include <stdio.h>
#include <string.h>
#include "automato.h"
#include "io.h"

/* Le e imprime um automato; retorna 0 se o arquivo e valido. */
static int mostra(const char *arq) {
    Automato a;
    if (auto_le(arq, &a) != 0) return 1;
    auto_imprime(&a);
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) { puts("selftest ok"); return 0; }
    if (argc > 2 && strcmp(argv[1], "--mostra") == 0) return mostra(argv[2]);
    puts("LFA_AFs - em construcao (veja issues no GitHub)");
    puts("uso: bin/lfa --mostra <arquivo.txt>");
    return 0;
}
