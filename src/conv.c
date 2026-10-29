/* conv.c - conversoes entre tipos de automato.
 * Item 1 (P1): multi_ini_para_afnlambda.
 * Itens 2 e 3 (P2): fecho_lambda, afnlambda_para_afn, afn_para_afd. */
#include <stdio.h>
#include <string.h>
#include "conv.h"

/* Item 1: AFN com varios estados iniciais -> AFN-lambda com um unico inicial.
 * Cria um estado novo "qi" com transicao lambda para cada inicial antigo.
 * Sem consumir simbolo, de qi o automato pode ir para qualquer inicial
 * antigo, entao a linguagem nao muda. Os finais continuam os mesmos: se um
 * inicial antigo for final, a palavra vazia segue aceita pelo fecho-lambda. */
int multi_ini_para_afnlambda(const Automato *in, Automato *out) {
    char nome[TAM_NOME];
    int qi;
    auto_copia(in, out);
    if (conj_conta(in->ini) <= 1) return 0;            /* ja tem um unico inicial */
    auto_nome_unico(out, "qi", nome);
    if ((qi = auto_adiciona_estado(out, nome)) < 0) {
        fprintf(stderr, "item 1: ja ha %d estados, nao cabe o novo estado inicial\n", MAX_EST);
        return 1;
    }
    out->delta[qi][LAMBDA] = in->ini;                  /* qi -&-> cada inicial antigo */
    out->ini = CONJ_UNITARIO(qi);
    return 0;
}

/* Uniao das transicoes delta[u][s] para todos os estados u em S. */
static Conj le_simbolo(const Automato *a, Conj s_conj, int s) {
    Conj dest = CONJ_VAZIO;
    for (int u = 0; u < a->n_est; u++) {
        if (CONJ_TEM(s_conj, u)) dest |= a->delta[u][s];
    }
    return dest;
}

/* Calcula todos os estados alcancaveis por lambda a partir do conjunto s. */
Conj fecho_lambda(const Automato *a, Conj s) {
    Conj fecho = s;
    int pilha[MAX_EST], topo = 0;
    for (int q = 0; q < a->n_est; q++) {
        if (CONJ_TEM(s, q)) pilha[topo++] = q;
    }
    while (topo > 0) {
        int u = pilha[--topo];
        Conj destinos = a->delta[u][LAMBDA];
        for (int v = 0; v < a->n_est; v++) {
            if (CONJ_TEM(destinos, v) && !CONJ_TEM(fecho, v)) {
                fecho |= CONJ_UNITARIO(v);
                pilha[topo++] = v;
            }
        }
    }
    return fecho;
}

/* Converte AFN-lambda em AFN equivalente sem transicoes lambda. */
int afnlambda_para_afn(const Automato *in, Automato *out) {
    if (!in || !out) return -1;
    Automato res;
    auto_copia(in, &res);
    res.fin = CONJ_VAZIO;
    for (int q = 0; q < in->n_est; q++) {
        Conj fecho_q = fecho_lambda(in, CONJ_UNITARIO(q));
        if ((fecho_q & in->fin) != CONJ_VAZIO) res.fin |= CONJ_UNITARIO(q);
        for (int s = 0; s < in->n_sim; s++) {
            res.delta[q][s] = fecho_lambda(in, le_simbolo(in, fecho_q, s));
        }
        res.delta[q][LAMBDA] = CONJ_VAZIO;
    }
    *out = res;
    return 0;
}

/* Retorna o indice de target em subconjuntos, ou -1 se nao encontrado. */
static int busca_subconjuntos(const Conj subconjuntos[], int n, Conj target) {
    for (int i = 0; i < n; i++) {
        if (subconjuntos[i] == target) return i;
    }
    return -1;
}

/* Nome do estado do AFD: "{q0,q1}", ou "∅" se vazio. Se nao couber em TAM_NOME,
 * usa "S<i>": nunca repete, porque os outros nomes comecam com '{' ou sao "∅". */
static void nome_subconjunto(const Automato *a, Conj c, int i, char nome[TAM_NOME]) {
    char buf[MAX_EST * TAM_NOME + 3] = "{";
    if (c == CONJ_VAZIO) {
        snprintf(nome, TAM_NOME, "\xE2\x88\x85");
        return;
    }
    for (int q = 0; q < a->n_est; q++) {
        if (CONJ_TEM(c, q)) {
            if (buf[1]) strcat(buf, ",");
            strcat(buf, a->nome[q]);
        }
    }
    strcat(buf, "}");
    if (strlen(buf) < TAM_NOME) strcpy(nome, buf);
    else snprintf(nome, TAM_NOME, "S%d", i);
}

/* Cadastra um novo subconjunto no AFD. Retorna o indice ou -1 se estouro. */
static int cadastra_subconjunto(const Automato *in, Automato *res,
                                Conj subconj[], int *total, Conj dest) {
    if (*total >= MAX_EST) {
        fprintf(stderr, "item 3: o AFD passaria de %d estados\n", MAX_EST);
        return -1;
    }
    int idx = (*total)++;
    subconj[idx] = dest;
    nome_subconjunto(in, dest, idx, res->nome[idx]);
    res->n_est = *total;
    if ((dest & in->fin) != CONJ_VAZIO) res->fin |= CONJ_UNITARIO(idx);
    return idx;
}

/* Converte AFN em AFD equivalente pelo metodo da construcao de subconjuntos. */
int afn_para_afd(const Automato *entrada, Automato *saida) {
    if (!entrada || !saida) return -1;
    Automato res;
    auto_zera(&res);
    res.n_sim = entrada->n_sim;
    memcpy(res.alfa, entrada->alfa, (size_t)entrada->n_sim);

    Conj subconj[MAX_EST];
    int total = 0;
    int i0 = cadastra_subconjunto(entrada, &res, subconj, &total,
                                  fecho_lambda(entrada, entrada->ini));
    if (i0 < 0) return -1;
    res.ini = CONJ_UNITARIO(i0);

    for (int atual = 0; atual < total; atual++) {
        for (int s = 0; s < entrada->n_sim; s++) {
            Conj dest = fecho_lambda(entrada, le_simbolo(entrada, subconj[atual], s));
            int idx = busca_subconjuntos(subconj, total, dest);
            if (idx == -1) {
                idx = cadastra_subconjunto(entrada, &res, subconj, &total, dest);
                if (idx < 0) return -1;
            }
            res.delta[atual][s] = CONJ_UNITARIO(idx);
        }
    }
    *saida = res;
    return 0;
}
