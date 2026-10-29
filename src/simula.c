#include <stdio.h>
#include "simula.h"
#include "conv.h"

/* Reune os destinos de todos os estados ativos ao consumir um simbolo. */
static Conj avanca(const Automato *a, Conj atual, int simbolo) {
    Conj proximos = CONJ_VAZIO;
    for (int q = 0; q < a->n_est; q++)
        if (CONJ_TEM(atual, q)) proximos |= a->delta[q][simbolo];
    return proximos;
}

/* Aceita se algum caminho terminar em estado final apos consumir a palavra. */
int aceita(const Automato *a, const char *palavra) {
    Conj atual = fecho_lambda(a, a->ini);
    for (const char *p = palavra; *p; p++) {
        int simbolo = auto_indice_simbolo(a, *p);
        if (simbolo < 0) {
            return 0;
        }
        atual = fecho_lambda(a, avanca(a, atual, simbolo));
        if (atual == CONJ_VAZIO) return 0;
    }
    return (atual & a->fin) != CONJ_VAZIO;
}

/* Executa um lote de testes (aceitas ou rejeitadas) e contabiliza acertos. */
static int testa_lote(const Automato *a, char palavras[][TAM_PALAVRA], int n,
                      int esperado_aceita, int *passou) {
    for (int i = 0; i < n; i++) {
        int r = aceita(a, palavras[i]);
        int ok = (r == esperado_aceita);
        if (ok) (*passou)++;
        printf("Palavra \"%s\": esperado %s, obtido %s [%s]\n",
               palavras[i], esperado_aceita ? "ACEITA" : "REJEITA",
               r ? "ACEITA" : "REJEITA", ok ? "OK" : "FALHOU");
    }
    return n;
}

/* Testa as palavras-teste do automato exibindo esperado vs obtido. */
int testa_palavras_automato(const Automato *a, const PalavrasTeste *t) {
    int total = 0, passou = 0;
    if (!t || (t->n_aceitas == 0 && t->n_rejeitadas == 0)) {
        puts("Nenhuma palavra-teste cadastrada para este automato.");
        return 0;
    }
    puts("--- Teste automatico de palavras ---");
    total += testa_lote(a, (char (*)[TAM_PALAVRA])t->aceitas, t->n_aceitas, 1, &passou);
    total += testa_lote(a, (char (*)[TAM_PALAVRA])t->rejeitadas, t->n_rejeitadas, 0, &passou);
    printf("Resultado: %d/%d testes passaram.\n", passou, total);
    return total - passou;
}

/* TODO: issue #15 */
void testa_terminal(const Automato *a) { (void)a; }
int  testa_arquivo(const Automato *a, const char *arq) { (void)a; (void)arq; return -1; }
