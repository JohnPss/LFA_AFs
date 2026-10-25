/* Testes de src/minimiza.c (issue #11: afd_completa e afd_remove_inalcancaveis). */
#include <string.h>
#include "teste.h"
#include "minimiza.h"

#define TAM_MAX 8   /* compara todas as palavras de tamanho 0..8 */

/* Simulacao de referencia de um AFD (completa ou incompleta) para o oraculo local. */
static int aceita_afd_ref(const Automato *a, const char *w) {
    int q = conj_primeiro(a->ini);
    for (; *w; w++) {
        int s = auto_indice_simbolo(a, *w);
        if (s < 0 || a->delta[q][s] == CONJ_VAZIO) return 0;
        q = conj_primeiro(a->delta[q][s]);
    }
    return CONJ_TEM(a->fin, q) != 0;
}

/* x e y aceitam exatamente as mesmas palavras de tamanho pos..TAM_MAX? */
static int mesma_linguagem(const Automato *x, const Automato *y, char *w, int pos) {
    w[pos] = '\0';
    if (aceita_afd_ref(x, w) != aceita_afd_ref(y, w)) {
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

/* AFD ja completo deve sair inalterado (mesmos estados, finais e transicoes). */
static void testa_ja_completo(void) {
    Automato in, out;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_simbolo(&in, 'b');
    auto_adiciona_estado(&in, "q0");
    auto_adiciona_estado(&in, "q1");
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&in, 0, 0, 1);
    auto_adiciona_transicao(&in, 0, 1, 0);
    auto_adiciona_transicao(&in, 1, 0, 1);
    auto_adiciona_transicao(&in, 1, 1, 0);
    CHECA(afd_completa(&in, &out) == 0);
    CHECA(auto_e_completo(&out));
    CHECA(out.n_est == 2 && out.ini == in.ini && out.fin == in.fin);
    CHECA(memcmp(out.delta, in.delta, sizeof in.delta) == 0);
    CHECA(equivalentes(&in, &out));
}

/* AFD sem nenhuma transicao: cria estado "morto" e aponta tudo para ele. */
static void testa_sem_transicoes_e_colisao(void) {
    Automato in, out;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_simbolo(&in, 'b');
    auto_adiciona_estado(&in, "morto");     /* colisao proposital com "morto" */
    auto_adiciona_estado(&in, "q1");
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(0);              /* aceita apenas palavra vazia */
    CHECA(afd_completa(&in, &out) == 0);
    CHECA(auto_e_afd(&out) && auto_e_completo(&out));
    CHECA(out.n_est == 3 && strcmp(out.nome[2], "morto_") == 0);
    CHECA(!CONJ_TEM(out.fin, 2));
    for (int q = 0; q < 3; q++)
        for (int s = 0; s < 2; s++)
            CHECA(out.delta[q][s] == CONJ_UNITARIO(2));
    CHECA(equivalentes(&in, &out));
}

/* AFD com 64 estados incompleto ou entrada nao-AFD: retorna erro sem crash. */
static void testa_erros_completa_e_inalcancaveis(void) {
    Automato in, out;
    char nome[TAM_NOME];
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    for (int i = 0; i < MAX_EST; i++) {
        sprintf(nome, "q%d", i);
        auto_adiciona_estado(&in, nome);
    }
    in.ini = CONJ_UNITARIO(0);
    fprintf(stderr, "(os 3 erros abaixo sao esperados pelo teste)\n");
    CHECA(afd_completa(&in, &out) != 0);
    in.ini = CONJ_UNITARIO(0) | CONJ_UNITARIO(1);   /* 2 iniciais -> nao e AFD */
    CHECA(afd_completa(&in, &out) != 0);
    CHECA(afd_remove_inalcancaveis(&in, &out) != 0);
}

/* Remove inalcancavel isolado e inalcancavel que aponta para alcancavel. */
static void testa_remove_inalcancaveis(void) {
    Automato in, out, out2;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_simbolo(&in, 'b');
    auto_adiciona_estado(&in, "q0");        /* 0: inicial alcancavel */
    auto_adiciona_estado(&in, "isolado");   /* 1: inalcancavel isolado (final) */
    auto_adiciona_estado(&in, "q2");        /* 2: alcancavel (final) */
    auto_adiciona_estado(&in, "fantasma");  /* 3: inalcancavel com saida p/ q0 e q2 */
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(1) | CONJ_UNITARIO(2);
    auto_adiciona_transicao(&in, 0, 0, 2);
    auto_adiciona_transicao(&in, 0, 1, 0);
    auto_adiciona_transicao(&in, 2, 0, 2);
    auto_adiciona_transicao(&in, 2, 1, 0);
    auto_adiciona_transicao(&in, 3, 0, 0);
    auto_adiciona_transicao(&in, 3, 1, 2);
    CHECA(afd_remove_inalcancaveis(&in, &out) == 0);
    CHECA(out.n_est == 2 && strcmp(out.nome[0], "q0") == 0 && strcmp(out.nome[1], "q2") == 0);
    CHECA(out.ini == CONJ_UNITARIO(0) && out.fin == CONJ_UNITARIO(1));
    CHECA(equivalentes(&in, &out));
    CHECA(afd_remove_inalcancaveis(&out, &out2) == 0);  /* tudo alcancavel -> inalterado */
    CHECA(out2.n_est == out.n_est && memcmp(out2.delta, out.delta, sizeof out.delta) == 0);
}

int main(void) {
    testa_ja_completo();
    testa_sem_transicoes_e_colisao();
    testa_erros_completa_e_inalcancaveis();
    testa_remove_inalcancaveis();
    return FIM_TESTES();
}
