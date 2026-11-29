#include <string.h>
#include <stdio.h>
#include "teste.h"
#include "automato.h"
#include "io.h"
#include "conv.h"
#include "equiv.h"

static void testa_conversao_afn_exemplo(void) {
    Automato entrada, saida;
    CHECA(auto_le("exemplos/afn_exemplo.json", &entrada) == 0);
    CHECA(afn_para_afd(&entrada, &saida) == 0);
    CHECA(saida.n_est == 3);
    CHECA(auto_e_afd(&saida));
    CHECA(auto_e_completo(&saida));

    for (int q = 0; q < saida.n_est; q++) {
        for (int s = 0; s < saida.n_sim; s++) {
            CHECA(conj_conta(saida.delta[q][s]) == 1);
        }
    }

    CHECA(conj_igual(saida.ini, CONJ_UNITARIO(0)));
    CHECA(CONJ_TEM(saida.fin, 2));
}

static void testa_estado_morto(void) {
    Automato entrada, saida;
    auto_zera(&entrada);
    auto_adiciona_simbolo(&entrada, 'a');
    auto_adiciona_simbolo(&entrada, 'b');
    auto_adiciona_estado(&entrada, "q0");
    auto_adiciona_estado(&entrada, "q1");
    entrada.ini = CONJ_UNITARIO(0);
    entrada.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&entrada, 0, 0, 1);

    CHECA(afn_para_afd(&entrada, &saida) == 0);
    CHECA(auto_e_afd(&saida));
    CHECA(auto_e_completo(&saida));

    int achou_morto = 0;
    for (int q = 0; q < saida.n_est; q++) {
        if (strcmp(saida.nome[q], "\xE2\x88\x85") == 0) achou_morto = 1;
    }
    CHECA(achou_morto == 1);
}

static void testa_lambda_multi_iniciais(void) {
    Automato entrada, saida;
    auto_zera(&entrada);
    auto_adiciona_simbolo(&entrada, 'a');
    auto_adiciona_simbolo(&entrada, 'b');
    auto_adiciona_estado(&entrada, "q0");
    auto_adiciona_estado(&entrada, "q1");
    auto_adiciona_estado(&entrada, "q2");
    entrada.ini = conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(1));
    entrada.fin = CONJ_UNITARIO(2);
    auto_adiciona_transicao(&entrada, 0, LAMBDA, 1);
    auto_adiciona_transicao(&entrada, 1, 0, 2);

    CHECA(afn_para_afd(&entrada, &saida) == 0);
    CHECA(auto_e_afd(&saida));
    CHECA(auto_e_completo(&saida));
}

static void testa_quinto_do_fim(void) {
    /* 5o simbolo do fim e 'a': AFD resultante deve ter exatamente 32 estados */
    Automato entrada, saida;
    auto_zera(&entrada);
    auto_adiciona_simbolo(&entrada, 'a');
    auto_adiciona_simbolo(&entrada, 'b');
    for (int i = 0; i <= 5; i++) {
        char nome[TAM_NOME];
        snprintf(nome, sizeof(nome), "estado%d", i);
        auto_adiciona_estado(&entrada, nome);
    }
    entrada.ini = CONJ_UNITARIO(0);
    entrada.fin = CONJ_UNITARIO(5);
    auto_adiciona_transicao(&entrada, 0, 0, 0);
    auto_adiciona_transicao(&entrada, 0, 1, 0);
    auto_adiciona_transicao(&entrada, 0, 0, 1);
    for (int i = 1; i <= 4; i++) {
        auto_adiciona_transicao(&entrada, i, 0, i + 1);
        auto_adiciona_transicao(&entrada, i, 1, i + 1);
    }

    CHECA(afn_para_afd(&entrada, &saida) == 0);
    CHECA(saida.n_est == 32);
    CHECA(auto_e_afd(&saida));
    CHECA(auto_e_completo(&saida));

    /* Verifica que nenhum par de estados tem o mesmo nome */
    for (int i = 0; i < saida.n_est; i++) {
        for (int j = i + 1; j < saida.n_est; j++) {
            CHECA(strcmp(saida.nome[i], saida.nome[j]) != 0);
        }
    }
}

/* AFN "o k-esimo simbolo a partir do fim e 'a'" (k + 1 estados): o AFD tem 2^k estados. */
static void monta_kesimo_do_fim(Automato *entrada, int k) {
    auto_zera(entrada);
    auto_adiciona_simbolo(entrada, 'a');
    auto_adiciona_simbolo(entrada, 'b');
    for (int i = 0; i <= k; i++) {
        char nome[TAM_NOME];
        snprintf(nome, sizeof(nome), "q%d", i);
        auto_adiciona_estado(entrada, nome);
    }
    entrada->ini = CONJ_UNITARIO(0);
    entrada->fin = CONJ_UNITARIO(k);
    auto_adiciona_transicao(entrada, 0, 0, 0);
    auto_adiciona_transicao(entrada, 0, 1, 0);
    auto_adiciona_transicao(entrada, 0, 0, 1);
    for (int i = 1; i < k; i++) {
        auto_adiciona_transicao(entrada, i, 0, i + 1);
        auto_adiciona_transicao(entrada, i, 1, i + 1);
    }
}

static void testa_estouro_max_est(void) {
    static Automato entrada, saida;
    /* 7o do fim: 128 estados (passava do limite antigo de 64) */
    monta_kesimo_do_fim(&entrada, 7);
    CHECA(afn_para_afd(&entrada, &saida) == 0 && saida.n_est == 128 && auto_e_afd(&saida));
    CHECA(equivalentes(&entrada, &saida, 10, NULL) == 1);
    /* 8o do fim: exatamente MAX_EST = 256 estados, no limite */
    monta_kesimo_do_fim(&entrada, 8);
    CHECA(afn_para_afd(&entrada, &saida) == 0 && saida.n_est == MAX_EST && auto_e_completo(&saida));
    CHECA(equivalentes(&entrada, &saida, 11, NULL) == 1);
    /* 9o do fim: exigiria 512 estados (> MAX_EST); deve falhar com mensagem, sem crash */
    monta_kesimo_do_fim(&entrada, 9);
    fprintf(stderr, "(o erro abaixo e esperado pelo teste)\n");
    CHECA(afn_para_afd(&entrada, &saida) != 0);
}

int main(void) {
    testa_conversao_afn_exemplo();
    testa_estado_morto();
    testa_lambda_multi_iniciais();
    testa_quinto_do_fim();
    testa_estouro_max_est();
    return FIM_TESTES();
}
