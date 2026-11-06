/* Testes das issues #16 e #17: produto alcancavel e linguagens binarias. */
#include <string.h>
#include "teste.h"
#include "equiv.h"
#include "minimiza.h"
#include "produto.h"
#include "simula.h"

/* Confere a definicao de cada operacao para todas as palavras ate tamanho 8. */
static void confere_operacoes(const Automato *a, const Automato *b) {
    Automato u, inter, sub, a_antes = *a, b_antes = *b;
    char contra[TAM_PALAVRA];
    CHECA(afd_uniao(a, b, &u) == 0);
    CHECA(afd_intersecao(a, b, &inter) == 0);
    CHECA(afd_subtracao(a, b, &sub) == 0);
    CHECA(auto_e_afd(&u) && auto_e_completo(&u));
    CHECA(auto_e_afd(&inter) && auto_e_completo(&inter));
    CHECA(auto_e_afd(&sub) && auto_e_completo(&sub));
    CHECA(propriedade_uniao(a, b, &u, 8, contra) == 1);
    CHECA(propriedade_intersecao(a, b, &inter, 8, contra) == 1);
    CHECA(propriedade_subtracao(a, b, &sub, 8, contra) == 1);
    CHECA(memcmp(a, &a_antes, sizeof *a) == 0);
    CHECA(memcmp(b, &b_antes, sizeof *b) == 0);
}

/* Os arquivos da issue #17 exercitam alfabetos iguais e diferentes. */
static void testa_exemplos(void) {
    Automato a, b, c, u, inter, ab, ba, comp_b, a_e_nao_b;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.txt", &a) == 0);
    CHECA(auto_le("exemplos/op_b.txt", &b) == 0);
    CHECA(auto_le("exemplos/op_c.txt", &c) == 0);
    confere_operacoes(&a, &b);
    confere_operacoes(&a, &c);
    confere_operacoes(&b, &c);
    CHECA(afd_uniao(&a, &b, &u) == 0 && u.n_est == 4);
    CHECA(afd_intersecao(&a, &b, &inter) == 0 && inter.n_est == 4);
    CHECA(afd_subtracao(&a, &b, &ab) == 0);
    CHECA(afd_subtracao(&b, &a, &ba) == 0);
    CHECA(aceita(&ab, "") && !aceita(&ba, ""));
    CHECA(!aceita(&ab, "ab") && aceita(&ba, "ab"));
    CHECA(afd_complemento(&b, &comp_b) == 0);
    CHECA(afd_intersecao(&a, &comp_b, &a_e_nao_b) == 0);
    CHECA(equivalentes(&ab, &a_e_nao_b, 8, contra) == 1);
    CHECA(afd_uniao(&a, &c, &u) == 0);
    CHECA(u.n_est == 5 && u.n_sim == 3);
    CHECA(u.alfa[0] == 'a' && u.alfa[1] == 'b' && u.alfa[2] == 'c');
    CHECA(aceita(&u, "") && aceita(&u, "b") && aceita(&u, "c"));
    CHECA(!aceita(&u, "a") && !aceita(&u, "ac"));
    CHECA(afd_intersecao(&a, &c, &inter) == 0 && inter.fin == CONJ_VAZIO);
    CHECA(afd_subtracao(&a, &c, &ab) == 0);
    CHECA(equivalentes(&a, &ab, 8, contra) == 1);
}

/* Identidades A op A e a linguagem vazia. */
static void testa_identidades(void) {
    Automato a, vazio, u, inter, sub;
    char contra[TAM_PALAVRA];
    CHECA(auto_le("exemplos/op_a.txt", &a) == 0);
    CHECA(afd_uniao(&a, &a, &u) == 0);
    CHECA(afd_intersecao(&a, &a, &inter) == 0);
    CHECA(afd_subtracao(&a, &a, &sub) == 0);
    CHECA(equivalentes(&a, &u, 8, contra) == 1);
    CHECA(equivalentes(&a, &inter, 8, contra) == 1);
    CHECA(sub.fin == CONJ_VAZIO);
    vazio = a;
    vazio.fin = CONJ_VAZIO;
    confere_operacoes(&a, &vazio);
    CHECA(afd_uniao(&a, &vazio, &u) == 0 && equivalentes(&a, &u, 8, contra) == 1);
    CHECA(afd_intersecao(&a, &vazio, &inter) == 0 && inter.fin == CONJ_VAZIO);
    CHECA(afd_subtracao(&a, &vazio, &sub) == 0 && equivalentes(&a, &sub, 8, contra) == 1);
}

/* Completar entradas parciais e nao criar pares inalcancaveis. */
static void testa_incompleto_e_inalcancavel(void) {
    Automato a, b, u;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_estado(&a, "inicio");
    auto_adiciona_estado(&a, "isolado");
    a.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(0);
    b = a;
    b.fin = CONJ_VAZIO;
    CHECA(afd_uniao(&a, &b, &u) == 0);
    CHECA(u.n_est == 2 && auto_e_completo(&u));
    CHECA(aceita(&u, "") && !aceita(&u, "a"));
    confere_operacoes(&a, &b);
}

/* Cria ciclos cujo produto alcancavel tem mmc(n,m) pares. */
static void monta_ciclo(Automato *a, int n, int final) {
    auto_zera(a);
    auto_adiciona_simbolo(a, 'a');
    for (int i = 0; i < n; i++) {
        char nome[TAM_NOME];
        snprintf(nome, sizeof nome, "q%d", i);
        auto_adiciona_estado(a, nome);
        auto_adiciona_transicao(a, i, 0, (i + 1) % n);
    }
    a->ini = CONJ_UNITARIO(0);
    a->fin = CONJ_UNITARIO(final);
}

/* Limites de estados, simbolos e entradas nao deterministicas falham com erro. */
static void testa_limites_e_erros(void) {
    Automato a, b, o;
    monta_ciclo(&a, 8, 0);
    monta_ciclo(&b, 7, 0);
    CHECA(afd_uniao(&a, &b, &o) == 0 && o.n_est == 56);
    monta_ciclo(&a, 9, 0);
    monta_ciclo(&b, 8, 0);
    CHECA(afd_uniao(&a, &b, &o) != 0); /* 72 pares alcancaveis */
    monta_ciclo(&a, 1, 0);
    monta_ciclo(&b, 1, 0);
    for (char c = 'b'; c <= 'i'; c++) auto_adiciona_simbolo(&a, c);
    for (char c = 'j'; c <= 'q'; c++) auto_adiciona_simbolo(&b, c);
    CHECA(afd_uniao(&a, &b, &o) != 0); /* 17 simbolos */
    monta_ciclo(&b, 1, 0);
    a = b;
    auto_adiciona_estado(&a, "q1");
    a.ini = CONJ_UNITARIO(0) | CONJ_UNITARIO(1);
    CHECA(afd_uniao(&a, &b, &o) != 0);
    a = b;
    auto_adiciona_transicao(&a, 0, LAMBDA, 0);
    CHECA(afd_uniao(&a, &b, &o) != 0);
    a = b;
    auto_adiciona_estado(&a, "q1");
    auto_adiciona_transicao(&a, 0, 0, 1);
    CHECA(afd_uniao(&a, &b, &o) != 0);
    CHECA(afd_uniao(NULL, &b, &o) != 0);
}

/* Dois contadores independentes de modulo 8 geram exatamente 64 pares. */
static void testa_limite_exato_e_nomes(void) {
    Automato a, b, o;
    char contra[TAM_PALAVRA];
    auto_zera(&a);
    auto_zera(&b);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_simbolo(&a, 'b');
    auto_adiciona_simbolo(&b, 'a');
    auto_adiciona_simbolo(&b, 'b');
    for (int i = 0; i < 8; i++) {
        char nome[TAM_NOME];
        snprintf(nome, sizeof nome, "estado_muito_longo_%010d", i);
        auto_adiciona_estado(&a, nome);
        auto_adiciona_estado(&b, nome);
        auto_adiciona_transicao(&a, i, 0, (i + 1) % 8);
        auto_adiciona_transicao(&a, i, 1, i);
        auto_adiciona_transicao(&b, i, 0, i);
        auto_adiciona_transicao(&b, i, 1, (i + 1) % 8);
    }
    a.ini = b.ini = CONJ_UNITARIO(0);
    a.fin = b.fin = CONJ_UNITARIO(0);
    CHECA(afd_intersecao(&a, &b, &o) == 0 && o.n_est == 64);
    CHECA(auto_e_afd(&o) && auto_e_completo(&o));
    for (int i = 0; i < o.n_est; i++)
        for (int j = i + 1; j < o.n_est; j++) CHECA(strcmp(o.nome[i], o.nome[j]) != 0);
    CHECA(propriedade_intersecao(&a, &b, &o, 8, contra) == 1);
}

int main(void) {
    testa_exemplos();
    testa_identidades();
    testa_incompleto_e_inalcancavel();
    testa_limites_e_erros();
    testa_limite_exato_e_nomes();
    return FIM_TESTES();
}
