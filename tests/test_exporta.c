/* Testes do item 10: exportar .txt, .dot, .jff e .json (ida e volta). */
#include <string.h>
#include "teste.h"
#include "io.h"
#include "exporta.h"

#define TMP_TXT  "bin/test_exporta.txt"
#define TMP_DOT  "bin/test_exporta.dot"
#define TMP_JFF  "bin/test_exporta.jff"
#define TMP_JSON "bin/test_exporta.json"

/* Mesmos simbolos, estados (nomes e ordem), iniciais, finais e transicoes. */
static int iguais(const Automato *x, const Automato *y) {
    if (x->n_est != y->n_est || x->n_sim != y->n_sim) return 0;
    if (x->ini != y->ini || x->fin != y->fin) return 0;
    if (memcmp(x->alfa, y->alfa, (size_t)x->n_sim) != 0) return 0;
    for (int q = 0; q < x->n_est; q++) {
        if (strcmp(x->nome[q], y->nome[q]) != 0) return 0;
        for (int s = 0; s <= LAMBDA; s++)
            if ((s < x->n_sim || s == LAMBDA) && x->delta[q][s] != y->delta[q][s]) return 0;
    }
    return 1;
}

/* Salva em .txt, le de volta e compara com o original. */
static int ida_e_volta_txt(const Automato *a) {
    Automato b;
    return auto_salva_txt(a, TMP_TXT) == 0 && auto_le(TMP_TXT, &b) == 0 && iguais(a, &b);
}

/* Salva em .json, le de volta e compara com o original. */
static int ida_e_volta_json(const Automato *a) {
    Automato b;
    return auto_salva_json(a, TMP_JSON) == 0 && auto_le(TMP_JSON, &b) == 0 && iguais(a, &b);
}

/* O arquivo contem o trecho? */
static int contem(const char *arq, const char *trecho) {
    static char buf[65536];
    FILE *f = fopen(arq, "r");
    size_t n = f ? fread(buf, 1, sizeof buf - 1, f) : 0;
    buf[n] = '\0';
    if (f) fclose(f);
    return strstr(buf, trecho) != NULL;
}

static void testa_ida_e_volta_arquivos(void) {
    static const char *ARQS[] = {
        "exemplos/afn_exemplo.txt", "exemplos/afnlambda_exemplo.txt",
        "tests/casos/validos/formato_livre.txt",        /* 2 iniciais, sem finais, lambda */
        "tests/casos/validos/limite_64_estados.txt",    /* 64 estados de nome longo */
        "exemplos/quadro_exemplo.json",
    };
    for (int i = 0; i < (int)(sizeof ARQS / sizeof ARQS[0]); i++) {
        Automato a;
        CHECA(auto_le(ARQS[i], &a) == 0);
        if (!ida_e_volta_txt(&a)) printf("  ida e volta txt falhou: %s\n", ARQS[i]);
        CHECA(ida_e_volta_txt(&a));
        if (!ida_e_volta_json(&a)) printf("  ida e volta json falhou: %s\n", ARQS[i]);
        CHECA(ida_e_volta_json(&a));
    }
}

/* Round-trip JSON com palavras-teste e nome customizado. */
static void testa_ida_e_volta_json_com_testes(void) {
    Automato a, b;
    PalavrasTeste pt_in, pt_out;
    char nomes[1][TAM_AUTO_NOME];
    int n = 0;
    CHECA(auto_le("exemplos/quadro_exemplo.json", &a) == 0);
    pt_in.n_aceitas = 2;
    pt_in.n_rejeitadas = 1;
    strcpy(pt_in.aceitas[0], "abab");
    strcpy(pt_in.aceitas[1], "ab");
    strcpy(pt_in.rejeitadas[0], "abb");

    CHECA(auto_salva_json_com_testes(&a, TMP_JSON, "meu_auto", &pt_in) == 0);
    CHECA(auto_le_arquivo(TMP_JSON, &b, nomes, &pt_out, 1, &n) == 0);
    CHECA(n == 1);
    CHECA(strcmp(nomes[0], "meu_auto") == 0);
    CHECA(iguais(&a, &b));
    CHECA(pt_out.n_aceitas == 2 && pt_out.n_rejeitadas == 1);
    CHECA(strcmp(pt_out.aceitas[0], "abab") == 0);
    CHECA(strcmp(pt_out.rejeitadas[0], "abb") == 0);
}

/* Nomes que as conversoes vao gerar: subconjunto, par do produto, vazio (UTF-8). */
static void monta_nomes_gerados(Automato *a) {
    auto_zera(a);
    auto_adiciona_simbolo(a, '0');
    auto_adiciona_simbolo(a, '1');
    auto_adiciona_estado(a, "{q0,q1}");
    auto_adiciona_estado(a, "q0,p1");
    auto_adiciona_estado(a, "\xE2\x88\x85");      /* ∅ */
    a->ini = CONJ_UNITARIO(0);
    a->fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(a, 0, 0, 1);
    auto_adiciona_transicao(a, 0, 1, 2);
    auto_adiciona_transicao(a, 1, 0, 1);
    auto_adiciona_transicao(a, 1, 1, 1);
    auto_adiciona_transicao(a, 2, 0, 2);
    auto_adiciona_transicao(a, 2, 1, 2);
}

static void testa_nomes_gerados(void) {
    Automato a;
    monta_nomes_gerados(&a);
    CHECA(ida_e_volta_txt(&a));
    CHECA(ida_e_volta_json(&a));
    CHECA(auto_salva_dot(&a, TMP_DOT) == 0);
    CHECA(contem(TMP_DOT, "\"{q0,q1}\" -> \"q0,p1\" [label=\"0\"];"));
    CHECA(contem(TMP_DOT, "\"q0,p1\" -> \"q0,p1\" [label=\"0,1\"];"));
    CHECA(contem(TMP_DOT, "\"q0,p1\" [shape=doublecircle];"));
    CHECA(contem(TMP_DOT, "__ini0 -> \"{q0,q1}\";"));
}

/* Escape de aspas e barras em simbolos e nomes de estados no round-trip JSON e TXT. */
static void testa_escape_json_simbolos_e_nomes(void) {
    Automato a;
    auto_zera(&a);
    auto_adiciona_simbolo(&a, '\\');
    auto_adiciona_simbolo(&a, '"');
    auto_adiciona_estado(&a, "q\"0");
    auto_adiciona_estado(&a, "q\\1");
    a.ini = CONJ_UNITARIO(0);
    a.fin = CONJ_UNITARIO(1);
    auto_adiciona_transicao(&a, 0, 0, 1);
    auto_adiciona_transicao(&a, 1, 1, 0);
    auto_adiciona_transicao(&a, 0, LAMBDA, 1);
    CHECA(ida_e_volta_json(&a));
    CHECA(ida_e_volta_txt(&a));
}

static void testa_dot_e_jff_com_lambda(void) {
    Automato a;
    CHECA(auto_le("exemplos/afnlambda_exemplo.txt", &a) == 0);
    CHECA(auto_salva_dot(&a, TMP_DOT) == 0);
    CHECA(contem(TMP_DOT, "\"q0\" -> \"q1\" [label=\"\xCE\xBB\"];"));
    CHECA(auto_salva_jff(&a, TMP_JFF) == 0);
    CHECA(contem(TMP_JFF, "<state id=\"0\" name=\"q0\">"));
    CHECA(contem(TMP_JFF, "<initial/>") && contem(TMP_JFF, "<final/>"));
    CHECA(contem(TMP_JFF, "<from>0</from>\n\t\t\t<to>1</to>\n\t\t\t<read/>"));
    CHECA(contem(TMP_JFF, "<read>a</read>"));
}

/* Erros: JFLAP com 2 iniciais e pasta inexistente retornam != 0 sem crash. */
static void testa_erros(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/formato_livre.txt", &a) == 0);
    fprintf(stderr, "(os 5 erros abaixo sao esperados pelo teste)\n");
    CHECA(auto_salva_jff(&a, TMP_JFF) != 0);
    CHECA(auto_salva_txt(&a, "bin/pasta_que_nao_existe/x.txt") != 0);
    CHECA(auto_salva_dot(&a, "bin/pasta_que_nao_existe/x.dot") != 0);
    CHECA(auto_salva_json(&a, "bin/pasta_que_nao_existe/x.json") != 0);
    a.ini = CONJ_UNITARIO(0);
    CHECA(auto_salva_jff(&a, "bin/pasta_que_nao_existe/x.jff") != 0);
}

int main(void) {
    testa_ida_e_volta_arquivos();
    testa_ida_e_volta_json_com_testes();
    testa_nomes_gerados();
    testa_escape_json_simbolos_e_nomes();
    testa_dot_e_jff_com_lambda();
    testa_erros();
    return FIM_TESTES();
}
