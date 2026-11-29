#include "teste.h"
#include "conv.h"
#include "simula.h"

/* AFN sobre {a,b} que aceita exatamente as palavras terminadas em "ab". */
static void monta_afn_final_ab(Automato *a) {
    auto_zera(a);
    auto_adiciona_simbolo(a, 'a');
    auto_adiciona_simbolo(a, 'b');
    auto_adiciona_estado(a, "q0");
    auto_adiciona_estado(a, "q1");
    auto_adiciona_estado(a, "q2");
    a->ini = CONJ_UNITARIO(0);
    a->fin = CONJ_UNITARIO(2);
    auto_adiciona_transicao(a, 0, 0, 0);
    auto_adiciona_transicao(a, 0, 0, 1);
    auto_adiciona_transicao(a, 0, 1, 0);
    auto_adiciona_transicao(a, 1, 1, 2);
}

static void testa_afd(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_estado(&a, "par");
    auto_adiciona_estado(&a, "impar");
    a.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(0);
    auto_adiciona_transicao(&a, 0, 0, 1);
    auto_adiciona_transicao(&a, 1, 0, 0);
    CHECA(aceita(&a, ""));
    CHECA(aceita(&a, "aa"));
    CHECA(!aceita(&a, "a"));
}

static void testa_afn(void) {
    Automato a;
    monta_afn_final_ab(&a);
    CHECA(aceita(&a, "ab"));
    CHECA(aceita(&a, "aab"));
    CHECA(aceita(&a, "abab"));
    CHECA(!aceita(&a, ""));
    CHECA(!aceita(&a, "aba"));
}

/* Percorre lambda no começo, no meio e no fim: q0-&-q1-a-q2-&-q3-b-q4-&-q5. */
static void testa_afnlambda(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_simbolo(&a, 'b');
    for (int q = 0; q < 6; q++) {
        char nome[] = "q0";
        nome[1] = (char)('0' + q);
        auto_adiciona_estado(&a, nome);
    }
    a.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(5);
    auto_adiciona_transicao(&a, 0, LAMBDA, 1);
    auto_adiciona_transicao(&a, 1, 0, 2);
    auto_adiciona_transicao(&a, 2, LAMBDA, 3);
    auto_adiciona_transicao(&a, 3, 1, 4);
    auto_adiciona_transicao(&a, 4, LAMBDA, 5);
    CHECA(aceita(&a, "ab"));
    CHECA(!aceita(&a, "a"));
    CHECA(!aceita(&a, "abb"));
}

static void testa_palavra_vazia(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_estado(&a, "q0");
    auto_adiciona_estado(&a, "q1");
    a.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(0);
    CHECA(aceita(&a, ""));
    a.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&a, 0, LAMBDA, 1);
    CHECA(aceita(&a, ""));
    a.fin = CONJ_VAZIO;
    CHECA(!aceita(&a, ""));
}

static void testa_afd_incompleto_e_simbolo_invalido(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_simbolo(&a, 'b');
    auto_adiciona_estado(&a, "q0");
    auto_adiciona_estado(&a, "q1");
    a.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&a, 0, 0, 1);
    CHECA(aceita(&a, "a"));
    CHECA(!aceita(&a, "b"));
    CHECA(!aceita(&a, "aa"));
    CHECA(!aceita(&a, "c"));
}

static void testa_varios_iniciais(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, 'a');
    auto_adiciona_simbolo(&a, 'b');
    auto_adiciona_estado(&a, "q0");
    auto_adiciona_estado(&a, "q1");
    auto_adiciona_estado(&a, "q2");
    a.ini = conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(1));
    a.fin = CONJ_UNITARIO(2);
    auto_adiciona_transicao(&a, 0, 0, 2);
    auto_adiciona_transicao(&a, 1, 1, 2);
    CHECA(aceita(&a, "a"));
    CHECA(aceita(&a, "b"));
    CHECA(!aceita(&a, ""));
    CHECA(!aceita(&a, "ab"));
}

/* Compara AFN e AFD em todas as 1 + 2 + ... + 2^8 = 511 palavras. */
static void testa_equivalencia_ate_tamanho_8(void) {
    Automato afn, afd;
    char palavra[9];
    monta_afn_final_ab(&afn);
    int resultado = afn_para_afd(&afn, &afd);
    CHECA(resultado == 0);
    if (resultado != 0) return;
    for (int tamanho = 0; tamanho <= 8; tamanho++) {
        unsigned total = 1U << tamanho;
        for (unsigned codigo = 0; codigo < total; codigo++) {
            for (int i = 0; i < tamanho; i++)
                palavra[i] = (codigo & (1U << i)) ? 'b' : 'a';
            palavra[tamanho] = '\0';
            CHECA(aceita(&afn, palavra) == aceita(&afd, palavra));
        }
    }
}

/* Arquivo ausente devolve erro ao chamador, alem de mostrar o aviso. */
static void testa_arquivo_ausente(void) {
    Automato a;
    auto_zera(&a);
    CHECA(testa_arquivo(&a, "tests/casos/arquivo_ausente_15.txt") != 0);
}

int main(void) {
    testa_afd();
    testa_afn();
    testa_afnlambda();
    testa_palavra_vazia();
    testa_afd_incompleto_e_simbolo_invalido();
    testa_varios_iniciais();
    testa_equivalencia_ate_tamanho_8();
    testa_arquivo_ausente();
    return FIM_TESTES();
}
