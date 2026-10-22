/* Testes dos itens 2a e 2b: fecho_lambda e afnlambda_para_afn. */
#include <string.h>
#include "teste.h"
#include "automato.h"
#include "io.h"
#include "conv.h"

/* 1. Testa fecho-lambda com caminhos lineares e ciclos */
static void testa_fecho_ciclos(void) {
    Automato a;
    auto_zera(&a);

    /* Cria 3 estados: q0, q1, q2 */
    auto_adiciona_estado(&a, "q0");
    auto_adiciona_estado(&a, "q1");
    auto_adiciona_estado(&a, "q2");

    /* Ciclo de lambda: q0 -> q1 e q1 -> q0 */
    auto_adiciona_transicao(&a, 0, LAMBDA, 1);
    auto_adiciona_transicao(&a, 1, LAMBDA, 0);

    /* Transicao linear: q1 -> q2 */
    auto_adiciona_transicao(&a, 1, LAMBDA, 2);

    /* O fecho de q0 deve conter q0, q1 e q2, sem entrar em loop infinito */
    Conj f0 = fecho_lambda(&a, CONJ_UNITARIO(0));
    CHECA(CONJ_TEM(f0, 0));
    CHECA(CONJ_TEM(f0, 1));
    CHECA(CONJ_TEM(f0, 2));
    CHECA(conj_conta(f0) == 3);

    /* O fecho de q2 nao tem saidas: deve conter apenas q2 */
    Conj f2 = fecho_lambda(&a, CONJ_UNITARIO(2));
    CHECA(f2 == CONJ_UNITARIO(2));
}

/* 2. Testa a conversao do arquivo exemplos/afnlambda_exemplo.txt */
static void testa_conversao_exemplo(void) {
    Automato in, out;

    /* Le o arquivo de exemplo */
    CHECA(auto_le("exemplos/afnlambda_exemplo.txt", &in) == 0);

    /* Converte AFN-lambda para AFN */
    CHECA(afnlambda_para_afn(&in, &out) == 0);

    /* Verifica se todos os lambdas foram eliminados */
    for (int q = 0; q < out.n_est; q++) {
        CHECA(out.delta[q][LAMBDA] == CONJ_VAZIO);
    }

    /* No exemplo original, q0 -> q1 por lambda, e q1 e final.
     * Logo, no novo AFN, q0 tambem DEVE ser final! */
    CHECA(CONJ_TEM(out.fin, 0));
    CHECA(CONJ_TEM(out.fin, 1));

    /* Checa idempotencia / protecao: converter para o mesmo ponteiro (&out, &out) */
    CHECA(afnlambda_para_afn(&out, &out) == 0);
}

int main(void) {
    testa_fecho_ciclos();
    testa_conversao_exemplo();
    return FIM_TESTES();
}