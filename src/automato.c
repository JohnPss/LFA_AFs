#include <string.h>
#include "automato.h"

/* Zera tudo: sem estados, sem simbolos, sem transicoes. */
void auto_zera(Automato *a) { memset(a, 0, sizeof *a); }

int auto_indice_simbolo(const Automato *a, char c) {
    for (int i = 0; i < a->n_sim; i++)
        if (a->alfa[i] == c) return i;
    return -1;
}

int auto_indice_estado(const Automato *a, const char *nome) {
    for (int i = 0; i < a->n_est; i++)
        if (strcmp(a->nome[i], nome) == 0) return i;
    return -1;
}

/* AFD: um unico inicial, sem lambda, no maximo 1 destino por (estado, simbolo). */
int auto_e_afd(const Automato *a) {
    if (a->ini == 0 || (a->ini & (a->ini - 1))) return 0;   /* exatamente 1 bit */
    for (int q = 0; q < a->n_est; q++) {
        if (a->delta[q][LAMBDA]) return 0;
        for (int s = 0; s < a->n_sim; s++) {
            Conj d = a->delta[q][s];
            if (d & (d - 1)) return 0;                      /* mais de 1 destino */
        }
    }
    return 1;
}

/* Completo: todo (q,a) tem exatamente 1 destino. */
int auto_e_completo(const Automato *a) {
    for (int q = 0; q < a->n_est; q++)
        for (int s = 0; s < a->n_sim; s++)
            if (a->delta[q][s] == 0) return 0;
    return 1;
}
