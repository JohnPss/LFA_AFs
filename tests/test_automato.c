/* Testes de src/automato.c (issue #5). */
#include <string.h>
#include "teste.h"
#include "automato.h"

static void testa_conjuntos(void) {
    CHECA(conj_conta(CONJ_VAZIO) == 0);
    CHECA(conj_conta(0x5ULL) == 2);
    CHECA(conj_conta(~0ULL) == 64);
    CHECA(conj_primeiro(CONJ_VAZIO) == -1);
    CHECA(conj_primeiro(0x8ULL) == 3);
    CHECA(conj_primeiro(CONJ_UNITARIO(63)) == 63);
    CHECA(conj_todos(-1) == CONJ_VAZIO);
    CHECA(conj_todos(0) == CONJ_VAZIO);
    CHECA(conj_todos(3) == 0x7ULL);
    CHECA(conj_todos(64) == ~0ULL);
    CHECA(conj_todos(65) == ~0ULL);
    CHECA(CONJ_TEM(0x5ULL, 2) && !CONJ_TEM(0x5ULL, 1));
}

static void testa_construcao(void) {
    Automato a, b;
    char nome[TAM_NOME];
    auto_zera(&a);
    CHECA(auto_adiciona_simbolo(&a, 'a') == 0);
    CHECA(auto_adiciona_simbolo(&a, 'b') == 1);
    CHECA(auto_adiciona_estado(&a, "q0") == 0);
    CHECA(auto_adiciona_estado(&a, "q1") == 1);
    CHECA(auto_indice_estado(&a, "q1") == 1);
    CHECA(auto_indice_estado(&a, "q9") == -1);
    CHECA(auto_indice_simbolo(&a, 'b') == 1);
    CHECA(auto_indice_simbolo(&a, 'z') == -1);

    auto_adiciona_transicao(&a, 0, 0, 1);
    auto_adiciona_transicao(&a, 0, 0, 1);              /* repetida: idempotente */
    auto_adiciona_transicao(&a, 0, LAMBDA, 0);
    CHECA(a.delta[0][0] == CONJ_UNITARIO(1));
    CHECA(a.delta[0][LAMBDA] == CONJ_UNITARIO(0));

    auto_copia(&a, &b);
    CHECA(b.n_est == 2 && b.n_sim == 2 && b.delta[0][0] == CONJ_UNITARIO(1));
    b.delta[0][0] = 0;                                 /* copia e independente */
    CHECA(a.delta[0][0] == CONJ_UNITARIO(1));

    auto_nome_unico(&a, "q0", nome);
    CHECA(strcmp(nome, "q0_") == 0);
    auto_nome_unico(&a, "qi", nome);
    CHECA(strcmp(nome, "qi") == 0);
}

static void testa_limites(void) {
    Automato a;
    char nome[TAM_NOME];
    auto_zera(&a);
    for (int i = 0; i < MAX_EST; i++) {
        sprintf(nome, "q%d", i);
        CHECA(auto_adiciona_estado(&a, nome) == i);
    }
    CHECA(auto_adiciona_estado(&a, "extra") == -1);
    CHECA(a.n_est == MAX_EST);
    for (int i = 0; i < MAX_SIM; i++)
        CHECA(auto_adiciona_simbolo(&a, (char)('a' + i)) == i);
    CHECA(auto_adiciona_simbolo(&a, 'z') == -1);

    auto_adiciona_estado(&a, "nao entra");             /* cheio: nao pode estragar nada */
    CHECA(auto_indice_estado(&a, "q63") == 63);
    auto_adiciona_transicao(&a, -1, 0, 0);             /* indices invalidos: ignorados sem UB */
    auto_adiciona_transicao(&a, 0, -1, 0);
    auto_adiciona_transicao(&a, 0, 0, -1);
    auto_adiciona_transicao(&a, 0, 0, MAX_EST);
    auto_adiciona_transicao(&a, MAX_EST, 0, 0);
    auto_adiciona_transicao(&a, 0, LAMBDA + 1, 0);
    CHECA(a.delta[0][0] == CONJ_VAZIO);

    auto_zera(&a);                                     /* nome longo e truncado */
    auto_adiciona_estado(&a, "um_nome_de_estado_muito_comprido_mesmo");
    CHECA(strlen(a.nome[0]) == TAM_NOME - 1);
}

/* q0 -a-> q1, q0 -b-> q0, q1 -a,b-> q1 : AFD completo */
static void monta_afd(Automato *a) {
    auto_zera(a);
    auto_adiciona_simbolo(a, 'a');
    auto_adiciona_simbolo(a, 'b');
    auto_adiciona_estado(a, "q0");
    auto_adiciona_estado(a, "q1");
    a->ini = CONJ_UNITARIO(0);
    a->fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(a, 0, 0, 1);
    auto_adiciona_transicao(a, 0, 1, 0);
    auto_adiciona_transicao(a, 1, 0, 1);
    auto_adiciona_transicao(a, 1, 1, 1);
}

static void testa_predicados(void) {
    Automato a;
    monta_afd(&a);
    CHECA(auto_e_afd(&a) && auto_e_completo(&a));

    a.delta[1][1] = 0;                                 /* falta (q1, b) */
    CHECA(auto_e_afd(&a) && !auto_e_completo(&a));

    monta_afd(&a);
    auto_adiciona_transicao(&a, 0, 0, 0);              /* (q0, a) -> {q0, q1} */
    CHECA(!auto_e_afd(&a));

    monta_afd(&a);
    auto_adiciona_transicao(&a, 0, LAMBDA, 1);         /* lambda */
    CHECA(!auto_e_afd(&a));

    monta_afd(&a);
    a.ini |= CONJ_UNITARIO(1);                         /* dois iniciais */
    CHECA(!auto_e_afd(&a));

    monta_afd(&a);
    a.ini = CONJ_VAZIO;                                /* nenhum inicial */
    CHECA(!auto_e_afd(&a));
}

/* Nome no limite de 31 caracteres: "morto", "morto_", ... ate "morto" + 26 '_' ja existem. */
static void testa_nome_unico_no_limite(void) {
    Automato a;
    char nome[TAM_NOME], base[TAM_NOME] = "morto";
    auto_zera(&a);
    for (int i = 0; i < 27; i++) {
        auto_adiciona_estado(&a, base);
        if (i < 26) strcat(base, "_");
    }
    auto_nome_unico(&a, "morto", nome);
    CHECA(auto_indice_estado(&a, nome) < 0);
    CHECA(strlen(nome) == TAM_NOME - 1 && strcmp(nome + TAM_NOME - 3, "00") == 0);
    auto_adiciona_estado(&a, nome);                    /* "..._00" ocupado -> "..._01" */
    auto_nome_unico(&a, "morto", nome);
    CHECA(auto_indice_estado(&a, nome) < 0 && strcmp(nome + TAM_NOME - 3, "01") == 0);
}

int main(void) {
    testa_conjuntos();
    testa_construcao();
    testa_limites();
    testa_predicados();
    testa_nome_unico_no_limite();
    return FIM_TESTES();
}
