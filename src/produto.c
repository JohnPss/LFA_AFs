/* Produto cartesiano alcancavel para as operacoes binarias de AFD (#16 e #17). */
#include <stdio.h>
#include <string.h>
#include "produto.h"
#include "minimiza.h"

enum Modo { UNIAO, INTERSECAO, SUBTRACAO };

/* Une os alfabetos na ordem de A e depois dos simbolos novos de B. */
static int unifica_alfabetos(const Automato *a, const Automato *b, Automato *o) {
    auto_zera(o);
    for (int origem = 0; origem < 2; origem++) {
        const Automato *atual = origem == 0 ? a : b;
        for (int s = 0; s < atual->n_sim; s++) {
            char c = atual->alfa[s];
            if (auto_indice_simbolo(o, c) >= 0) continue;
            if (auto_adiciona_simbolo(o, c) < 0) {
                fprintf(stderr, "produto_base: alfabeto comum excede %d símbolos\n", MAX_SIM);
                return 1;
            }
        }
    }
    return 0;
}

/* Copia os estados e remapeia as transicoes para as colunas do alfabeto comum. */
static void remapeia(const Automato *in, const Automato *alfa, Automato *out) {
    auto_zera(out);
    out->n_est = in->n_est;
    out->n_sim = alfa->n_sim;
    out->ini = in->ini;
    out->fin = in->fin;
    memcpy(out->nome, in->nome, sizeof out->nome);
    for (int s = 0; s < alfa->n_sim; s++) out->alfa[s] = alfa->alfa[s];
    for (int q = 0; q < in->n_est; q++)
        for (int s = 0; s < in->n_sim; s++)
            out->delta[q][auto_indice_simbolo(out, in->alfa[s])] = in->delta[q][s];
}

/* Define os finais de um par segundo a operacao solicitada. */
static int par_final(const Automato *a, const Automato *b, int p, int q, enum Modo modo) {
    int fa = CONJ_TEM(a->fin, p) != 0, fb = CONJ_TEM(b->fin, q) != 0;
    if (modo == UNIAO) return fa || fb;
    if (modo == INTERSECAO) return fa && fb;
    return fa && !fb;
}

/* Busca um par existente; a lista cresce em ordem BFS a partir do inicial. */
static int busca_par(const int pa[MAX_EST], const int pb[MAX_EST], int n, int p, int q) {
    for (int i = 0; i < n; i++)
        if (pa[i] == p && pb[i] == q) return i;
    return -1;
}

/* Insere um par novo, mantendo nomes unicos mesmo quando precisam ser abreviados.
 * O nome do par e "(p,q)": os parenteses deixam claro onde cada par comeca e termina
 * em listas como {(par,q0),(impar,q1)}. */
static int insere_par(const Automato *a, const Automato *b, Automato *o,
                     int pa[MAX_EST], int pb[MAX_EST], int p, int q, enum Modo modo) {
    char base[2 * TAM_NOME + 4], nome[TAM_NOME];
    int i = busca_par(pa, pb, o->n_est, p, q);
    if (i >= 0) return i;
    if (o->n_est == MAX_EST) {
        fprintf(stderr, "produto_base: produto excede %d estados alcançáveis\n", MAX_EST);
        return -1;
    }
    snprintf(base, sizeof base, "(%s,%s)", a->nome[p], b->nome[q]);
    auto_nome_unico(o, base, nome);
    i = auto_adiciona_estado(o, nome);
    pa[i] = p; pb[i] = q;
    if (par_final(a, b, p, q, modo)) conj_poe(&o->fin, i);
    return i;
}

/* Expande somente pares alcancaveis, criando a transicao deterministica de cada simbolo. */
static int percorre_pares(const Automato *a, const Automato *b, Automato *o, enum Modo modo) {
    int pa[MAX_EST], pb[MAX_EST];
    int inicial = insere_par(a, b, o, pa, pb, conj_primeiro(a->ini), conj_primeiro(b->ini), modo);
    if (inicial < 0) return 1;
    o->ini = CONJ_UNITARIO(inicial);
    for (int i = 0; i < o->n_est; i++) {
        for (int s = 0; s < o->n_sim; s++) {
            int p = conj_primeiro(a->delta[pa[i]][s]);
            int q = conj_primeiro(b->delta[pb[i]][s]);
            int destino = insere_par(a, b, o, pa, pb, p, q, modo);
            if (destino < 0) return 1;
            auto_adiciona_transicao(o, i, s, destino);
        }
    }
    return 0;
}

/* Remapeia e completa ambos sobre Sigma_A uniao Sigma_B antes de montar o produto. */
static int produto_base(const Automato *a, const Automato *b, Automato *o, enum Modo modo) {
    static Automato alfa, ar, br, ac, bc;               /* static: ~280 KB cada, fora da pilha */
    if (!a || !b || !o || !auto_e_afd(a) || !auto_e_afd(b)) {
        fprintf(stderr, "produto_base: entradas devem ser AFDs (converta antes pelo menu)\n");
        return 1;
    }
    if (unifica_alfabetos(a, b, &alfa) != 0) return 1;
    remapeia(a, &alfa, &ar);
    remapeia(b, &alfa, &br);
    if (afd_completa(&ar, &ac) != 0 || afd_completa(&br, &bc) != 0) return 1;
    auto_zera(o);
    for (int s = 0; s < alfa.n_sim; s++) auto_adiciona_simbolo(o, alfa.alfa[s]);
    return percorre_pares(&ac, &bc, o, modo);
}

/* Uniao: o par e final quando A ou B aceita. */
int afd_uniao(const Automato *a, const Automato *b, Automato *o) {
    return produto_base(a, b, o, UNIAO);
}

/* Intersecao: o par e final quando A e B aceitam. */
int afd_intersecao(const Automato *a, const Automato *b, Automato *o) {
    return produto_base(a, b, o, INTERSECAO);
}

/* Subtracao A-B: o par e final quando A aceita e B rejeita. */
int afd_subtracao(const Automato *a, const Automato *b, Automato *o) {
    return produto_base(a, b, o, SUBTRACAO);
}
