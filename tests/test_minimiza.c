/* Testes de src/minimiza.c (issues #11, #12 e #13: afd_completa, afd_remove_inalcancaveis, afd_minimiza, afd_complemento). */
#include <string.h>
#include "teste.h"
#include "io.h"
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

/* w pertence a comp se e somente se w nao pertence a orig, para todo |w| <= TAM_MAX. */
static int linguagem_complementar(const Automato *orig, const Automato *comp, char *w, int pos) {
    w[pos] = '\0';
    if (aceita_afd_ref(comp, w) != !aceita_afd_ref(orig, w)) {
        printf("  complemento falhou na palavra \"%s\"\n", w);
        return 0;
    }
    if (pos == TAM_MAX) return 1;
    for (int s = 0; s < orig->n_sim; s++) {
        w[pos] = orig->alfa[s];
        if (!linguagem_complementar(orig, comp, w, pos + 1)) return 0;
    }
    return 1;
}

static int eh_complemento(const Automato *orig, const Automato *comp) {
    char w[TAM_MAX + 1];
    return linguagem_complementar(orig, comp, w, 0);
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

/* Complemento de AFD incompleto (morto implicito vira final) e duplo complemento. */
static void testa_complemento_incompleto_e_duplo(void) {
    Automato in, comp, comp2;
    CHECA(auto_le("exemplos/complemento_incompleto.txt", &in) == 0);
    CHECA(!auto_e_completo(&in));
    CHECA(afd_complemento(&in, &comp) == 0);
    CHECA(auto_e_afd(&comp) && auto_e_completo(&comp));
    CHECA(comp.n_est == 4 && strcmp(comp.nome[3], "morto") == 0);
    CHECA(CONJ_TEM(comp.fin, 3) && !CONJ_TEM(comp.fin, 2));
    CHECA(eh_complemento(&in, &comp));
    CHECA(afd_complemento(&comp, &comp2) == 0);
    CHECA(equivalentes(&in, &comp2));
}

/* AFD que aceita nada -> complemento aceita tudo (incluindo vazia) e vice-versa. */
static void testa_complemento_tudo_e_nada(void) {
    Automato nada, tudo, nada2;
    auto_zera(&nada);
    auto_adiciona_simbolo(&nada, 'a');
    auto_adiciona_simbolo(&nada, 'b');
    auto_adiciona_estado(&nada, "q0");
    nada.ini = CONJ_UNITARIO(0);
    nada.fin = CONJ_VAZIO;                      /* aceita nada */
    CHECA(afd_complemento(&nada, &tudo) == 0);
    CHECA(aceita_afd_ref(&tudo, ""));           /* aceita palavra vazia */
    CHECA(eh_complemento(&nada, &tudo));
    CHECA(afd_complemento(&tudo, &nada2) == 0); /* tudo -> complemento aceita nada */
    CHECA(nada2.fin == CONJ_VAZIO);
    CHECA(eh_complemento(&tudo, &nada2));
}

/* AFD com 64 estados: incompleto retorna erro; completo inverte mascara de 64 bits sem UB. */
static void testa_complemento_64_estados(void) {
    Automato in, comp;
    char nome[TAM_NOME];
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    for (int i = 0; i < MAX_EST; i++) {
        sprintf(nome, "q%d", i);
        auto_adiciona_estado(&in, nome);
    }
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(0) | CONJ_UNITARIO(63);
    fprintf(stderr, "(o erro abaixo de 64 estados incompleto e esperado)\n");
    CHECA(afd_complemento(&in, &comp) != 0);
    for (int i = 0; i < MAX_EST; i++) auto_adiciona_transicao(&in, i, 0, (i + 1) % MAX_EST);
    CHECA(afd_complemento(&in, &comp) == 0);
    CHECA(comp.fin == ~(CONJ_UNITARIO(0) | CONJ_UNITARIO(63)));
    CHECA(eh_complemento(&in, &comp));
}

/* 3 exemplos classicos conferidos (Hopcroft 8->5, a*ba* 6->3, mod 4 par 4->2) + idempotencia. */
static void testa_minimiza_classicos(void) {
    Automato in, min, min2;
    CHECA(auto_le("exemplos/min_hopcroft.txt", &in) == 0);
    CHECA(afd_minimiza(&in, &min) == 0);
    CHECA(auto_e_afd(&min) && auto_e_completo(&min));
    CHECA(min.n_est == 5 && strcmp(min.nome[0], "{A,E}") == 0 && strcmp(min.nome[1], "{B,H}") == 0);
    CHECA(equivalentes(&in, &min));
    CHECA(afd_minimiza(&min, &min2) == 0);
    CHECA(min2.n_est == min.n_est && memcmp(min2.delta, min.delta, sizeof min.delta) == 0);

    CHECA(auto_le("exemplos/min_6estados.txt", &in) == 0);
    CHECA(afd_minimiza(&in, &min) == 0);
    CHECA(min.n_est == 3 && strcmp(min.nome[0], "{q0,q1}") == 0 && strcmp(min.nome[1], "{q2,q3,q4}") == 0);
    CHECA(equivalentes(&in, &min));

    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    for (int i = 0; i < 4; i++) { char n[TAM_NOME]; sprintf(n, "q%d", i); auto_adiciona_estado(&in, n); }
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(0) | CONJ_UNITARIO(2);
    for (int i = 0; i < 4; i++) auto_adiciona_transicao(&in, i, 0, (i + 1) % 4);
    CHECA(afd_minimiza(&in, &min) == 0);
    CHECA(min.n_est == 2 && equivalentes(&in, &min));
}

/* Casos extremos da minimizacao: ja minimo, sem finais, todos finais, nomes longos e erro nao-AFD. */
static void testa_minimiza_extremos(void) {
    Automato in, min;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_simbolo(&in, 'b');
    for (int i = 0; i < 4; i++) {
        char n[TAM_NOME];
        sprintf(n, "estado_longo_%d", i);
        auto_adiciona_estado(&in, n);
        for (int s = 0; s < 2; s++) auto_adiciona_transicao(&in, i, s, (i + 1) % 4);
    }
    in.ini = CONJ_UNITARIO(0);
    in.fin = conj_todos(4);                     /* todos finais e completos -> 1 estado */
    CHECA(afd_minimiza(&in, &min) == 0);
    CHECA(min.n_est == 1 && min.fin == CONJ_UNITARIO(0) && equivalentes(&in, &min));
    in.fin = CONJ_VAZIO;                        /* sem finais -> 1 estado nao-final */
    CHECA(afd_minimiza(&in, &min) == 0);
    CHECA(min.n_est == 1 && min.fin == CONJ_VAZIO && equivalentes(&in, &min));
    in.ini = CONJ_UNITARIO(0) | CONJ_UNITARIO(1);
    fprintf(stderr, "(o erro abaixo de nao-AFD em afd_minimiza e esperado)\n");
    CHECA(afd_minimiza(&in, &min) != 0);
}

int main(void) {
    testa_ja_completo();
    testa_sem_transicoes_e_colisao();
    testa_erros_completa_e_inalcancaveis();
    testa_remove_inalcancaveis();
    testa_complemento_incompleto_e_duplo();
    testa_complemento_tudo_e_nada();
    testa_complemento_64_estados();
    testa_minimiza_classicos();
    testa_minimiza_extremos();
    return FIM_TESTES();
}
