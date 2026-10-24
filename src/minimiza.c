/* minimiza.c - completar, remover inalcancaveis, minimizar e complemento (P3). */
#include <stdio.h>
#include "minimiza.h"

/* Torna um AFD completo (total): se faltar alguma transicao (q, s), cria um
 * unico estado morto (sumidouro nao-final com auto-laco em todos os simbolos)
 * e direciona todas as transicoes vazias para ele. Necessario antes da
 * minimizacao, do complemento e do produto cartesiano, sem mudar a linguagem. */
int afd_completa(const Automato *in, Automato *out) {
    char nome[TAM_NOME];
    int morto;
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_completa: entrada nao e um AFD\n");
        return 1;
    }
    auto_copia(in, out);
    if (auto_e_completo(out)) return 0;                 /* ja e completo */
    auto_nome_unico(out, "morto", nome);
    if ((morto = auto_adiciona_estado(out, nome)) < 0) {
        fprintf(stderr, "afd_completa: ja ha %d estados, nao cabe o estado morto\n", MAX_EST);
        return 1;
    }
    for (int q = 0; q < out->n_est; q++)
        for (int s = 0; s < out->n_sim; s++)
            if (out->delta[q][s] == CONJ_VAZIO)
                auto_adiciona_transicao(out, q, s, morto);
    return 0;
}

/* TODO: issues #11 (afd_remove_inalcancaveis), #12, #13 */
int afd_remove_inalcancaveis(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }
int afd_minimiza(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }
int afd_complemento(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }
