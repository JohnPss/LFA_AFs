/* Issue #16: base do produto, alfabeto comum, BFS e limites. */
#include <string.h>
#include "teste.h"
#include "equiv.h"
#include "produto.h"
#include "minimiza.h"

/* Exercita os tres predicados na mesma base, sem alterar as entradas. */
static void testa_par_basico(void) {
    Automato a, b, u, inter, sub, copia_a, copia_b;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.json", &a) == 0);
    CHECA(auto_le("exemplos/op_b.json", &b) == 0);
    copia_a = a; copia_b = b;
    CHECA(afd_uniao(&a, &b, &u) == 0);
    CHECA(afd_intersecao(&a, &b, &inter) == 0);
    CHECA(afd_subtracao(&a, &b, &sub) == 0);
    CHECA(u.n_est == 4 && inter.n_est == 4 && sub.n_est == 4);
    CHECA(auto_e_completo(&u) && auto_e_completo(&inter) && auto_e_completo(&sub));
    CHECA(propriedade_uniao(&a, &b, &u, 8, contra) == 1);
    CHECA(propriedade_intersecao(&a, &b, &inter, 8, contra) == 1);
    CHECA(propriedade_subtracao(&a, &b, &sub, 8, contra) == 1);
    CHECA(memcmp(&a, &copia_a, sizeof a) == 0 && memcmp(&b, &copia_b, sizeof b) == 0);
}

/* Simbolo ausente em B e transicoes incompletas levam ao estado morto. */
static void testa_alfabeto_e_incompleto(void) {
    Automato a, b, u, inter;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.json", &a) == 0);
    auto_zera(&b);
    auto_adiciona_simbolo(&b, 'c');
    auto_adiciona_estado(&b, "sem_c");
    auto_adiciona_estado(&b, "com_c");
    b.ini = CONJ_UNITARIO(0);
    b.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&b, 0, 0, 1);
    auto_adiciona_transicao(&b, 1, 0, 1);
    CHECA(afd_uniao(&a, &b, &u) == 0);
    CHECA(afd_intersecao(&a, &b, &inter) == 0);
    CHECA(u.n_sim == 3 && u.alfa[0] == 'a' && u.alfa[1] == 'b' && u.alfa[2] == 'c');
    CHECA(auto_e_completo(&u) && auto_e_completo(&inter));
    CHECA(propriedade_uniao(&a, &b, &u, 8, contra) == 1);
    CHECA(propriedade_intersecao(&a, &b, &inter, 8, contra) == 1);
}

/* A op A preserva A nas duas primeiras operacoes e produz vazio na subtracao. */
static void testa_identidades_e_vazio(void) {
    Automato a, vazio, u, inter, sub;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.json", &a) == 0);
    CHECA(afd_uniao(&a, &a, &u) == 0);
    CHECA(afd_intersecao(&a, &a, &inter) == 0);
    CHECA(afd_subtracao(&a, &a, &sub) == 0);
    CHECA(equivalentes(&a, &u, 8, contra) == 1);
    CHECA(equivalentes(&a, &inter, 8, contra) == 1);
    CHECA(conj_igual(sub.fin, CONJ_VAZIO));
    vazio = a;
    vazio.fin = CONJ_VAZIO;
    CHECA(afd_uniao(&a, &vazio, &u) == 0);
    CHECA(afd_intersecao(&a, &vazio, &inter) == 0);
    CHECA(afd_subtracao(&a, &vazio, &sub) == 0);
    CHECA(equivalentes(&a, &u, 8, contra) == 1);
    CHECA(conj_igual(inter.fin, CONJ_VAZIO));
    CHECA(equivalentes(&a, &sub, 8, contra) == 1);
}

/* exemplos/op_c.json usa o alfabeto {b,c}, diferente do {a,b} de op_a: o
 * alfabeto comum do produto deve unir os dois (issue #17). */
static void testa_alfabetos_diferentes(void) {
    Automato a, c, u, inter, sub;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.json", &a) == 0);
    CHECA(auto_le("exemplos/op_c.json", &c) == 0);
    CHECA(afd_uniao(&a, &c, &u) == 0);
    CHECA(afd_intersecao(&a, &c, &inter) == 0);
    CHECA(afd_subtracao(&a, &c, &sub) == 0);
    CHECA(u.n_sim == 3 && u.alfa[0] == 'a' && u.alfa[1] == 'b' && u.alfa[2] == 'c');
    CHECA(propriedade_uniao(&a, &c, &u, 8, contra) == 1);
    CHECA(propriedade_intersecao(&a, &c, &inter, 8, contra) == 1);
    CHECA(propriedade_subtracao(&a, &c, &sub, 8, contra) == 1);
}

/* A subtracao nao e comutativa e equivale a intersecao com o complemento,
 * sobre o alfabeto comum (issue #17). */
static void testa_subtracao_nao_comutativa_e_via_complemento(void) {
    Automato a, b, sub_ab, sub_ba, nao_b, inter_comp;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.json", &a) == 0);
    CHECA(auto_le("exemplos/op_b.json", &b) == 0);
    CHECA(afd_subtracao(&a, &b, &sub_ab) == 0);
    CHECA(afd_subtracao(&b, &a, &sub_ba) == 0);
    CHECA(equivalentes(&sub_ab, &sub_ba, 8, contra) == 0); /* A-B != B-A */
    CHECA(afd_complemento(&b, &nao_b) == 0);
    CHECA(afd_intersecao(&a, &nao_b, &inter_comp) == 0);
    CHECA(equivalentes(&sub_ab, &inter_comp, 8, contra) == 1); /* A-B == A ∩ ¬B */
}

/* Ciclos de tamanhos coprimos alcancam todos os pares do produto. */
static void monta_ciclo(Automato *a, int n) {
    auto_zera(a);
    auto_adiciona_simbolo(a, 'a');
    for (int i = 0; i < n; i++) {
        char nome[TAM_NOME];
        snprintf(nome, sizeof nome, "q%d", i);
        auto_adiciona_estado(a, nome);
        auto_adiciona_transicao(a, i, 0, (i + 1) % n);
    }
    a->ini = a->fin = CONJ_UNITARIO(0);
}

/* Erros de tamanho e de entrada nao-AFD nao devem gerar produto valido. */
static void testa_erros(void) {
    Automato a, b, o;
    monta_ciclo(&a, 8);
    monta_ciclo(&b, 7);
    CHECA(afd_uniao(&a, &b, &o) == 0 && o.n_est == 56);
    monta_ciclo(&a, 9);
    monta_ciclo(&b, 8);
    CHECA(afd_uniao(&a, &b, &o) == 0 && o.n_est == 72);        /* passava do limite antigo (64) */
    monta_ciclo(&a, 17);
    monta_ciclo(&b, 15);
    CHECA(afd_uniao(&a, &b, &o) == 0 && o.n_est == 255);       /* 17 x 15 = 255 pares */
    monta_ciclo(&a, 17);
    monta_ciclo(&b, 16);
    CHECA(afd_uniao(&a, &b, &o) != 0);                         /* 272 pares > MAX_EST */
    monta_ciclo(&a, 1);
    monta_ciclo(&b, 1);
    for (char c = 'b'; c <= 'q'; c++) auto_adiciona_simbolo(&a, c);   /* a + 16 */
    for (char c = 'r'; c <= 'z'; c++) auto_adiciona_simbolo(&b, c);   /* a + 9 */
    for (char c = 'A'; c <= 'F'; c++) auto_adiciona_simbolo(&b, c);   /* + 6 = 32 no total */
    CHECA(afd_uniao(&a, &b, &o) == 0 && o.n_sim == MAX_SIM);
    auto_adiciona_simbolo(&b, 'G');
    CHECA(afd_uniao(&a, &b, &o) != 0); /* 33 simbolos */
    a = b;
    auto_adiciona_estado(&a, "q1");
    conj_poe(&a.ini, 1);
    CHECA(afd_uniao(&a, &b, &o) != 0);
}

int main(void) {
    testa_par_basico();
    testa_alfabeto_e_incompleto();
    testa_identidades_e_vazio();
    testa_alfabetos_diferentes();
    testa_subtracao_nao_comutativa_e_via_complemento();
    testa_erros();
    return FIM_TESTES();
}
