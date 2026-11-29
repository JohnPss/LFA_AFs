/* Testes do oraculo de equivalencia e propriedades por forca bruta (issue #21, P3). */
#include <string.h>
#include "teste.h"
#include "equiv.h"
#include "conv.h"
#include "minimiza.h"
#include "exporta.h"
#include "simula.h"

/* Monta AFD para A = {w in {a,b}* | #a(w) par} (estados 0=par, 1=impar). */
static void monta_afd_par_a(Automato *a) {
    auto_zera(a);
    auto_adiciona_simbolo(a, 'a');
    auto_adiciona_simbolo(a, 'b');
    auto_adiciona_estado(a, "par");
    auto_adiciona_estado(a, "impar");
    a->ini = CONJ_UNITARIO(0);
    a->fin = CONJ_UNITARIO(0);
    auto_adiciona_transicao(a, 0, 0, 1);
    auto_adiciona_transicao(a, 0, 1, 0);
    auto_adiciona_transicao(a, 1, 0, 0);
    auto_adiciona_transicao(a, 1, 1, 1);
}

/* Monta AFD para B = {w in {a,b}* | w termina em 'b'} (estados 0=nao_b, 1=fim_b). */
static void monta_afd_termina_b(Automato *b) {
    auto_zera(b);
    auto_adiciona_simbolo(b, 'a');
    auto_adiciona_simbolo(b, 'b');
    auto_adiciona_estado(b, "q0");
    auto_adiciona_estado(b, "q1");
    b->ini = CONJ_UNITARIO(0);
    b->fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(b, 0, 0, 0);
    auto_adiciona_transicao(b, 0, 1, 1);
    auto_adiciona_transicao(b, 1, 0, 0);
    auto_adiciona_transicao(b, 1, 1, 1);
}

/* Monta o produto manual de A (#a par) e B (termina em 'b') com mascara de finais fin_mask.
 * Estados: 0=(par,nao_b), 1=(par,fim_b), 2=(impar,nao_b), 3=(impar,fim_b). */
static void monta_produto_ab(Automato *p, Conj fin_mask) {
    auto_zera(p);
    auto_adiciona_simbolo(p, 'a');
    auto_adiciona_simbolo(p, 'b');
    for (int i = 0; i < 4; i++) {
        char n[TAM_NOME];
        sprintf(n, "p%d", i);
        auto_adiciona_estado(p, n);
    }
    p->ini = CONJ_UNITARIO(0);
    p->fin = fin_mask;
    /* 'a' inverte paridade de 'a' e vai para nao_b (0 ou 2); 'b' mantem paridade e vai para fim_b (1 ou 3) */
    auto_adiciona_transicao(p, 0, 0, 2); auto_adiciona_transicao(p, 0, 1, 1);
    auto_adiciona_transicao(p, 1, 0, 2); auto_adiciona_transicao(p, 1, 1, 1);
    auto_adiciona_transicao(p, 2, 0, 0); auto_adiciona_transicao(p, 2, 1, 3);
    auto_adiciona_transicao(p, 3, 0, 0); auto_adiciona_transicao(p, 3, 1, 3);
}

/* Testa a cadeia completa de conversoes (itens 1, 2, 3, 4, 9, 10) usando o oraculo. */
static void testa_cadeia_conversoes_e_exportacao(void) {
    Automato m, l, n, d, min, comp, reimp;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/multi_inicial.json", &m) == 0);
    CHECA(multi_ini_para_afnlambda(&m, &l) == 0);
    CHECA(afnlambda_para_afn(&l, &n) == 0);
    CHECA(afn_para_afd(&n, &d) == 0);
    CHECA(afd_minimiza(&d, &min) == 0);
    CHECA(equivalentes(&m, &l, EQUIV_TAM_PADRAO, contra) == 1);
    CHECA(equivalentes(&l, &n, EQUIV_TAM_PADRAO, contra) == 1);
    CHECA(equivalentes(&n, &d, EQUIV_TAM_PADRAO, contra) == 1);
    CHECA(equivalentes(&d, &min, EQUIV_TAM_PADRAO, contra) == 1);
    CHECA(equivalentes(&m, &min, EQUIV_TAM_PADRAO, contra) == 1);
    CHECA(afd_complemento(&min, &comp) == 0);
    CHECA(propriedade_complemento(&m, &comp, EQUIV_TAM_PADRAO, contra) == 1);
    CHECA(auto_salva_json(&min, "bin/test_equiv_tmp.json") == 0);
    CHECA(auto_le("bin/test_equiv_tmp.json", &reimp) == 0);
    CHECA(equivalentes(&min, &reimp, EQUIV_TAM_PADRAO, contra) == 1);
}

/* Testa deteccao de diferenca plantada (vazia, comprimento 1, comprimento 5 e alfabetos distintos). */
static void testa_diferenca_plantada(void) {
    Automato a, b;
    char contra[TAM_PALAVRA] = "xxx";
    monta_afd_par_a(&a);
    monta_afd_termina_b(&b);
    CHECA(equivalentes(&a, &b, EQUIV_TAM_PADRAO, contra) == 0);
    CHECA(strcmp(contra, "") == 0); /* "" tem 0 'a's (aceita em A) e nao termina em 'b' (rejeita em B) */

    /* Diferenca plantada exatamente no comprimento 5 ("aaaaa"): A=ciclo mod 6, B=completo em 5 estados */
    auto_zera(&a); auto_zera(&b);
    auto_adiciona_simbolo(&a, 'a'); auto_adiciona_simbolo(&b, 'a');
    for (int i = 0; i < 6; i++) {
        char n[TAM_NOME]; sprintf(n, "q%d", i);
        auto_adiciona_estado(&a, n); auto_adiciona_estado(&b, n);
        auto_adiciona_transicao(&a, i, 0, (i + 1) % 6);
        auto_adiciona_transicao(&b, i, 0, (i + 1) % 6);
    }
    a.ini = b.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(5);
    b.fin = CONJ_VAZIO;
    CHECA(equivalentes(&a, &b, 4, contra) == 1);
    CHECA(equivalentes(&a, &b, 5, contra) == 0 && strcmp(contra, "aaaaa") == 0);
}

/* Testa uniao de alfabetos distintos entre A e B. */
static void testa_alfabetos_distintos(void) {
    Automato a, b;
    char contra[TAM_PALAVRA] = "";
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_estado(&a, "q0");
    a.ini = a.fin = CONJ_UNITARIO(0);
    auto_adiciona_transicao(&a, 0, 0, 0);   /* A aceita a* sobre {a} */

    auto_copia(&a, &b);
    auto_adiciona_simbolo(&b, 'b');         /* B tem 'b' no alfabeto, mas sem transicao por 'b' -> tambem aceita so a* */
    CHECA(equivalentes(&a, &b, 6, contra) == 1);

    auto_adiciona_transicao(&b, 0, 1, 0);   /* Agora B aceita (a|b)* -> difere na palavra "b" */
    CHECA(equivalentes(&a, &b, 6, contra) == 0);
    CHECA(strcmp(contra, "b") == 0);
}

/* Testa propriedade_uniao, propriedade_intersecao, propriedade_subtracao e propriedade_complemento. */
static void testa_propriedades_operacoes(void) {
    Automato a, b, u, inter, sub, comp, errado;
    char contra[TAM_PALAVRA] = "";
    monta_afd_par_a(&a);
    monta_afd_termina_b(&b);
    /* A final em {0, 1}; B final em {1, 3} */
    monta_produto_ab(&u, conj_uniao(conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(1)), CONJ_UNITARIO(3)));
    monta_produto_ab(&inter, CONJ_UNITARIO(1));
    monta_produto_ab(&sub, CONJ_UNITARIO(0));
    CHECA(afd_complemento(&a, &comp) == 0);

    CHECA(propriedade_uniao(&a, &b, &u, 8, contra) == 1);
    CHECA(propriedade_intersecao(&a, &b, &inter, 8, contra) == 1);
    CHECA(propriedade_subtracao(&a, &b, &sub, 8, contra) == 1);
    CHECA(propriedade_complemento(&a, &comp, 8, contra) == 1);

    /* Planta defeito em cada resultado e garante que o oraculo detecta e devolve contraexemplo */
    errado = u; conj_tira(&errado.fin, 3);
    CHECA(propriedade_uniao(&a, &b, &errado, 8, contra) == 0 && strcmp(contra, "ab") == 0);
    errado = inter; conj_poe(&errado.fin, 0);
    CHECA(propriedade_intersecao(&a, &b, &errado, 8, contra) == 0 && strcmp(contra, "") == 0);
    errado = sub; errado.fin = CONJ_VAZIO;
    CHECA(propriedade_subtracao(&a, &b, &errado, 8, contra) == 0 && strcmp(contra, "") == 0);
    errado = comp; errado.fin = conj_uniao(conj_menos(errado.fin, CONJ_UNITARIO(0)),
                                           conj_menos(CONJ_UNITARIO(0), errado.fin));   /* inverte 0 */
    CHECA(propriedade_complemento(&a, &errado, 8, contra) == 0 && strcmp(contra, "") == 0);

    /* Garante que argumentos obrigatorios NULL (inclusive b) retornam -1 conforme equiv.h */
    CHECA(propriedade_uniao(NULL, &b, &u, 8, contra) == -1);
    CHECA(propriedade_uniao(&a, NULL, &u, 8, contra) == -1);
    CHECA(propriedade_uniao(&a, &b, NULL, 8, contra) == -1);
    CHECA(propriedade_intersecao(NULL, &b, &inter, 8, contra) == -1);
    CHECA(propriedade_intersecao(&a, NULL, &inter, 8, contra) == -1);
    CHECA(propriedade_intersecao(&a, &b, NULL, 8, contra) == -1);
    CHECA(propriedade_subtracao(NULL, &b, &sub, 8, contra) == -1);
    CHECA(propriedade_subtracao(&a, NULL, &sub, 8, contra) == -1);
    CHECA(propriedade_subtracao(&a, &b, NULL, 8, contra) == -1);
}

/* Testa validacao cruzada com as palavras-teste embutidas no formato JSON. */
static void testa_json_e_palavras_teste(void) {
    static Automato autos[4];
    static char nomes[4][TAM_AUTO_NOME];
    static PalavrasTeste pts[4];
    Automato afd;
    PalavrasTeste pt_ruim;
    char contra[TAM_PALAVRA] = "";
    int n = 0;
    CHECA(auto_le_arquivo("exemplos/quadro_exemplo.json", autos, nomes, pts, 4, &n) == 0 && n == 1);
    CHECA(afn_para_afd(&autos[0], &afd) == 0);
    CHECA(equivalentes_com_testes(&autos[0], &pts[0], &afd, NULL, 8, contra) == 1);

    /* Planta palavra-teste incorreta no JSON para garantir que a validacao cruzada detecta */
    pt_ruim = pts[0];
    strcpy(pt_ruim.aceitas[0], "bbb");  /* "bbb" e rejeitada pelo automato */
    CHECA(valida_palavras_teste(&autos[0], &pt_ruim, contra) == 0 && strcmp(contra, "bbb") == 0);
    CHECA(equivalentes_com_testes(&autos[0], &pt_ruim, &afd, NULL, 8, contra) == 0);
    CHECA(aceita(&autos[0], contra) == aceita(&afd, contra));
}

/* Testa o limite de seguranca (|Sigma|^N > 5 milhoes) e parametros invalidos. */
static void testa_limite_5_milhoes_e_erros(void) {
    Automato grande;
    char contra[TAM_PALAVRA];
    auto_zera(&grande);
    for (int s = 0; s < 10; s++) auto_adiciona_simbolo(&grande, (char)('a' + s));
    auto_adiciona_estado(&grande, "q0");
    grande.ini = CONJ_UNITARIO(0);
    /* |Sigma| = 10, N = 7 -> 10^7 = 10 milhoes > 5 milhoes: deve abortar retornando -1 */
    fprintf(stderr, "(os 3 avisos de aborto/parametro abaixo sao esperados pelo teste)\n");
    CHECA(equivalentes(&grande, &grande, 7, contra) == -1);
    CHECA(equivalentes(&grande, &grande, -1, contra) == -1);
    CHECA(equivalentes(NULL, &grande, 4, contra) == -1);
}

int main(void) {
    testa_cadeia_conversoes_e_exportacao();
    testa_diferenca_plantada();
    testa_alfabetos_distintos();
    testa_propriedades_operacoes();
    testa_json_e_palavras_teste();
    testa_limite_5_milhoes_e_erros();
    return FIM_TESTES();
}
