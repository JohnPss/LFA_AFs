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

/* Calcula o conjunto (bitmask) de estados alcancaveis a partir de a->ini
 * por ponto fixo: enquanto uma iteracao descobrir novos destinos pelas
 * transicoes do alfabeto, expande o conjunto alc. */
static Conj alcancaveis(const Automato *a) {
    Conj alc = a->ini, ant;
    do {
        ant = alc;
        for (int q = 0; q < a->n_est; q++)
            if (CONJ_TEM(alc, q))
                for (int s = 0; s < a->n_sim; s++)
                    alc |= a->delta[q][s];
    } while (alc != ant);
    return alc;
}

/* Remove estados que nao podem ser atingidos a partir do estado inicial.
 * Renumera os estados alcancaveis preservando a ordem original e remapeia
 * inicial, finais e transicoes (necessario antes da minimizacao de AFD). */
int afd_remove_inalcancaveis(const Automato *in, Automato *out) {
    Automato src;
    Conj alc;
    int novo[MAX_EST];
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_remove_inalcancaveis: entrada nao e um AFD\n");
        return 1;
    }
    src = *in;
    alc = alcancaveis(&src);
    auto_zera(out);
    for (int s = 0; s < src.n_sim; s++) auto_adiciona_simbolo(out, src.alfa[s]);
    for (int q = 0; q < src.n_est; q++)
        novo[q] = CONJ_TEM(alc, q) ? auto_adiciona_estado(out, src.nome[q]) : -1;
    for (int q = 0; q < src.n_est; q++) {
        if (novo[q] < 0) continue;
        if (CONJ_TEM(src.ini, q)) out->ini |= CONJ_UNITARIO(novo[q]);
        if (CONJ_TEM(src.fin, q)) out->fin |= CONJ_UNITARIO(novo[q]);
        for (int s = 0; s < src.n_sim; s++) {
            int d = conj_primeiro(src.delta[q][s]);
            if (d >= 0) auto_adiciona_transicao(out, novo[q], s, novo[d]);
        }
    }
    return 0;
}

/* TODO: issue #12 */
int afd_minimiza(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }

/* Constroi o complemento de um AFD: L(out) = Sigma* - L(in).
 * Primeiro completa o AFD (para que palavras que caiam em transicao
 * inexistente vao para o estado morto e passem a ser aceitas no complemento)
 * e depois inverte os estados finais usando conj_todos(out->n_est), que
 * evita shift indefinido quando n_est == 64. */
int afd_complemento(const Automato *in, Automato *out) {
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_complemento: entrada nao e AFD (converta antes pelo menu)\n");
        return 1;
    }
    if (afd_completa(in, out) != 0) return 1;
    out->fin = ~out->fin & conj_todos(out->n_est);
    return 0;
}
