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
    CHECA(conj_igual(f2, CONJ_UNITARIO(2)));
}

/* 2. Testa fecho-lambda de conjunto vazio e conjunto sem transicoes lambda */
static void testa_fecho_vazio_e_sem_lambda(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_estado(&a, "q0");
    auto_adiciona_estado(&a, "q1");
    auto_adiciona_transicao(&a, 0, 0, 1);

    /* Conjunto vazio deve produzir fecho vazio */
    CHECA(conj_igual(fecho_lambda(&a, CONJ_VAZIO), CONJ_VAZIO));

    /* Conjunto sem transicoes lambda deve retornar o proprio conjunto */
    CHECA(conj_igual(fecho_lambda(&a, CONJ_UNITARIO(0)), CONJ_UNITARIO(0)));
    CHECA(conj_igual(fecho_lambda(&a, CONJ_UNITARIO(1)), CONJ_UNITARIO(1)));
}

/* 3. Testa auto-laco lambda e lambda para multiplos destinos */
static void testa_fecho_autolaco_e_multiplos_destinos(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_estado(&a, "q0");
    auto_adiciona_estado(&a, "q1");
    auto_adiciona_estado(&a, "q2");
    auto_adiciona_estado(&a, "q3");

    /* Auto-laco lambda em q0 */
    auto_adiciona_transicao(&a, 0, LAMBDA, 0);
    CHECA(conj_igual(fecho_lambda(&a, CONJ_UNITARIO(0)), CONJ_UNITARIO(0)));

    /* Lambda de q0 para tres destinos distintos */
    auto_adiciona_transicao(&a, 0, LAMBDA, 1);
    auto_adiciona_transicao(&a, 0, LAMBDA, 2);
    auto_adiciona_transicao(&a, 0, LAMBDA, 3);

    Conj f0 = fecho_lambda(&a, CONJ_UNITARIO(0));
    CHECA(CONJ_TEM(f0, 0));
    CHECA(CONJ_TEM(f0, 1));
    CHECA(CONJ_TEM(f0, 2));
    CHECA(CONJ_TEM(f0, 3));
    CHECA(conj_conta(f0) == 4);
}

/* 4. Testa a conversao do arquivo exemplos/afnlambda_exemplo.json */
static void testa_conversao_exemplo(void) {
    Automato in, out;

    /* Le o arquivo de exemplo */
    CHECA(auto_le("exemplos/afnlambda_exemplo.json", &in) == 0);

    /* Converte AFN-lambda para AFN */
    CHECA(afnlambda_para_afn(&in, &out) == 0);

    /* Verifica se todos os lambdas foram eliminados */
    for (int q = 0; q < out.n_est; q++) {
        CHECA(conj_igual(out.delta[q][LAMBDA], CONJ_VAZIO));
    }

    /* No exemplo original, q0 -> q1 por lambda, e q1 e final.
     * Logo, no novo AFN, q0 tambem DEVE ser final! */
    CHECA(CONJ_TEM(out.fin, 0));
    CHECA(CONJ_TEM(out.fin, 1));

    /* Checa idempotencia / protecao: converter para o mesmo ponteiro (&out, &out) */
    CHECA(afnlambda_para_afn(&out, &out) == 0);
}

/* 5. Testa lambda no meio: q0 -a-> q1 -lambda-> q2 */
static void testa_conversao_lambda_no_meio(void) {
    Automato in, out;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_estado(&in, "q0");
    auto_adiciona_estado(&in, "q1");
    auto_adiciona_estado(&in, "q2");
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(2);
    auto_adiciona_transicao(&in, 0, 0, 1);
    auto_adiciona_transicao(&in, 1, LAMBDA, 2);

    CHECA(afnlambda_para_afn(&in, &out) == 0);
    CHECA(conj_igual(out.delta[0][LAMBDA], CONJ_VAZIO));
    CHECA(CONJ_TEM(out.delta[0][0], 1));
    CHECA(CONJ_TEM(out.delta[0][0], 2));
    CHECA(CONJ_TEM(out.fin, 1));
    CHECA(CONJ_TEM(out.fin, 2));
}

/* 6. Testa lambda antes e depois do simbolo: q0 -lambda-> q1 -a-> q2 -lambda-> q3 */
static void testa_conversao_lambda_antes_e_depois(void) {
    Automato in, out;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_estado(&in, "q0");
    auto_adiciona_estado(&in, "q1");
    auto_adiciona_estado(&in, "q2");
    auto_adiciona_estado(&in, "q3");
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(3);
    auto_adiciona_transicao(&in, 0, LAMBDA, 1);
    auto_adiciona_transicao(&in, 1, 0, 2);
    auto_adiciona_transicao(&in, 2, LAMBDA, 3);

    CHECA(afnlambda_para_afn(&in, &out) == 0);
    CHECA(CONJ_TEM(out.delta[0][0], 2));
    CHECA(CONJ_TEM(out.delta[0][0], 3));
    CHECA(CONJ_TEM(out.delta[1][0], 2));
    CHECA(CONJ_TEM(out.delta[1][0], 3));
    CHECA(CONJ_TEM(out.fin, 2));
    CHECA(CONJ_TEM(out.fin, 3));
}

/* 7. Testa entrada sem lambda: deve manter copia equivalente */
static void testa_conversao_sem_lambda(void) {
    Automato in, out;
    auto_zera(&in);
    auto_adiciona_simbolo(&in, 'a');
    auto_adiciona_simbolo(&in, 'b');
    auto_adiciona_estado(&in, "q0");
    auto_adiciona_estado(&in, "q1");
    in.ini = CONJ_UNITARIO(0);
    in.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&in, 0, 0, 1);
    auto_adiciona_transicao(&in, 1, 1, 0);

    CHECA(afnlambda_para_afn(&in, &out) == 0);
    CHECA(out.n_est == in.n_est);
    CHECA(out.n_sim == in.n_sim);
    CHECA(conj_igual(out.ini, in.ini));
    CHECA(conj_igual(out.fin, in.fin));
    CHECA(conj_igual(out.delta[0][0], in.delta[0][0]));
    CHECA(conj_igual(out.delta[1][1], in.delta[1][1]));
    CHECA(conj_igual(out.delta[0][LAMBDA], CONJ_VAZIO));
    CHECA(conj_igual(out.delta[1][LAMBDA], CONJ_VAZIO));
}

int main(void) {
    testa_fecho_ciclos();
    testa_fecho_vazio_e_sem_lambda();
    testa_fecho_autolaco_e_multiplos_destinos();
    testa_conversao_exemplo();
    testa_conversao_lambda_no_meio();
    testa_conversao_lambda_antes_e_depois();
    testa_conversao_sem_lambda();
    return FIM_TESTES();
}
