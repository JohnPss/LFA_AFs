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

/* TODO: issue #15 */
void testa_terminal(const Automato *a) { (void)a; }
int  testa_arquivo(const Automato *a, const char *arq) { (void)a; (void)arq; return -1; }
