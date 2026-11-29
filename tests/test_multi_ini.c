/* Testes do item 1 (issue #7): AFN com varios iniciais -> AFN-lambda. */
#include <string.h>
#include "teste.h"
#include "io.h"
#include "conv.h"

#define TAM_MAX 8   /* compara todas as palavras de tamanho 0..8 */

/* Simulacao de referencia, independente e so para este teste
 * (a oficial e aceita(), da issue #14; o oraculo geral e a issue #21). */
static Conj fecho_ref(const Automato *a, Conj s) {
    Conj ant;
    do {
        ant = s;
        for (int q = 0; q < a->n_est; q++)
            if (CONJ_TEM(s, q)) conj_une(&s, a->delta[q][LAMBDA]);
    } while (!conj_igual(s, ant));
    return s;
}

static int aceita_ref(const Automato *a, const char *w) {
    Conj atual = fecho_ref(a, a->ini);
    for (; *w; w++) {
        int s = auto_indice_simbolo(a, *w);
        Conj prox = CONJ_VAZIO;
        for (int q = 0; q < a->n_est; q++)
            if (CONJ_TEM(atual, q)) conj_une(&prox, a->delta[q][s]);
        atual = fecho_ref(a, prox);
    }
    return conj_intersecta(atual, a->fin);
}

/* x e y aceitam exatamente as mesmas palavras de tamanho pos..max? */
static int mesma_linguagem(const Automato *x, const Automato *y, char *w, int pos) {
    w[pos] = '\0';
    if (aceita_ref(x, w) != aceita_ref(y, w)) {
        printf("  difere na palavra \"%s\"\n", w);
        return 0;
    }
    if (pos == TAM_MAX) return 1;
    for (int s = 0; s < x->n_sim; s++) {
        w[pos] = x->alfa[s];
        if (!mesma_linguagem(x, y, w, pos + 1)) return 0;
    }
    return 1;
}

static int equivalentes(const Automato *x, const Automato *y) {
    char w[TAM_MAX + 1];
    return mesma_linguagem(x, y, w, 0);
}

/* Com 2 iniciais: +1 estado "qi", que vira o unico inicial e vai por lambda aos antigos. */
static void testa_dois_iniciais(void) {
    Automato in, out;
    CHECA(auto_le("exemplos/multi_inicial.json", &in) == 0);
    CHECA(multi_ini_para_afnlambda(&in, &out) == 0);
    CHECA(out.n_est == in.n_est + 1);
    CHECA(strcmp(out.nome[4], "qi") == 0);
    CHECA(conj_igual(out.ini, CONJ_UNITARIO(4)));
    CHECA(conj_igual(out.delta[4][LAMBDA], conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(2))));
    CHECA(conj_igual(out.fin, in.fin));
    for (int s = 0; s < out.n_sim; s++) CHECA(conj_igual(out.delta[4][s], CONJ_VAZIO));
    CHECA(in.n_est == 4 && conj_conta(in.ini) == 2);        /* entrada intacta */
    CHECA(equivalentes(&in, &out));
    CHECA(aceita_ref(&out, "a") && aceita_ref(&out, "b") && aceita_ref(&out, "abba"));
    CHECA(!aceita_ref(&out, "") && !aceita_ref(&out, "ba") && !aceita_ref(&out, "bba"));
}

/* Com 1 inicial: devolve uma copia, sem estado novo. */
static void testa_um_inicial(void) {
    Automato in, out;
    CHECA(auto_le("exemplos/afn_exemplo.json", &in) == 0);
    CHECA(multi_ini_para_afnlambda(&in, &out) == 0);
    CHECA(out.n_est == in.n_est && conj_igual(out.ini, in.ini) && conj_igual(out.fin, in.fin));
    for (int q = 0; q < in.n_est; q++)
        CHECA(memcmp(out.delta[q], in.delta[q], sizeof in.delta[q]) == 0);
}

/* 3 iniciais, um deles final: a palavra vazia continua aceita; nome "qi" ja existe. */
static void testa_tres_iniciais_e_colisao(void) {
    Automato in, out;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_estado(&in, "qi");
    auto_adiciona_estado(&in, "q1");
    auto_adiciona_estado(&in, "q2");
    in.ini = conj_todos(3);
    in.fin = CONJ_UNITARIO(2);
    auto_adiciona_transicao(&in, 0, 0, 1);
    CHECA(multi_ini_para_afnlambda(&in, &out) == 0);
    CHECA(strcmp(out.nome[3], "qi_") == 0);
    CHECA(conj_igual(out.delta[3][LAMBDA], conj_todos(3)));
    CHECA(aceita_ref(&out, ""));
    CHECA(equivalentes(&in, &out));
}

/* MAX_EST (256) estados e 2 iniciais: nao cabe o novo estado -> erro, sem crash. */
static void testa_estouro(void) {
    Automato in, out;
    char nome[TAM_NOME];
    auto_zera(&in);
    for (int i = 0; i < MAX_EST; i++) {
        sprintf(nome, "q%d", i);
        auto_adiciona_estado(&in, nome);
    }
    in.ini = conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(1));
    fprintf(stderr, "(o erro abaixo e esperado pelo teste)\n");
    CHECA(multi_ini_para_afnlambda(&in, &out) != 0);
}

int main(void) {
    testa_dois_iniciais();
    testa_um_inicial();
    testa_tres_iniciais_e_colisao();
    testa_estouro();
    return FIM_TESTES();
}
