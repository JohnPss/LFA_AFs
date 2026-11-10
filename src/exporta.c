/* exporta.c - item 10: salvar automatos em arquivo (.txt, .dot, .jff, .json).
 *   .txt   mesmo formato lido por auto_le (legado)
 *   .dot   Graphviz, para desenhar
 *   .jff   JFLAP, para abrir e testar no JFLAP
 *   .json  formato JSON com multiplos automatos e palavras-teste
 * Todas retornam 0 se ok ou 1 com mensagem em stderr. */
#include <stdio.h>
#include <string.h>
#include "exporta.h"

/* ---------- comum ---------- */

/* Abre o arquivo para escrita; se nao der (pasta inexistente, sem permissao), avisa em stderr e devolve NULL. */
static FILE *abre(const char *arq) {
    FILE *f = fopen(arq, "w");
    if (!f) fprintf(stderr, "%s: nao foi possivel criar o arquivo\n", arq);
    return f;
}

/* Fecha o arquivo e avisa se alguma escrita falhou (disco cheio etc.). */
static int fecha(FILE *f, const char *arq) {
    int erro = ferror(f);
    if (fclose(f) != 0 || erro) {
        fprintf(stderr, "%s: erro ao escrever o arquivo\n", arq);
        return 1;
    }
    return 0;
}

/* A coluna s existe? (os simbolos do alfabeto e a coluna LAMBDA) */
static int coluna_valida(const Automato *a, int s) { return s < a->n_sim || s == LAMBDA; }

/* Caractere da coluna s: o simbolo do alfabeto, ou '&' para lambda. */
static char simbolo(const Automato *a, int s) { return s == LAMBDA ? '&' : a->alfa[s]; }

/* ---------- .txt ---------- */

/* Escreve " nome1 nome2 ..." para cada estado do conjunto. */
static void txt_conjunto(FILE *f, const Automato *a, Conj c) {
    for (int q = 0; q < a->n_est; q++)
        if (CONJ_TEM(c, q)) fprintf(f, " %s", a->nome[q]);
}

/* Uma linha por (estado, simbolo) com destinos: "origem simbolo destino ...". */
static void txt_transicoes(FILE *f, const Automato *a) {
    fprintf(f, "transicoes:\n");
    for (int q = 0; q < a->n_est; q++)
        for (int s = 0; s <= LAMBDA; s++) {
            if (!coluna_valida(a, s) || !a->delta[q][s]) continue;
            fprintf(f, "%s %c", a->nome[q], simbolo(a, s));
            txt_conjunto(f, a, a->delta[q][s]);
            fprintf(f, "\n");
        }
}

/* Salva no formato .txt legado; auto_le le de volta o mesmo automato (ida e volta sem perda). */
int auto_salva_txt(const Automato *a, const char *arq) {
    FILE *f = abre(arq);
    if (!f) return 1;
    fprintf(f, "alfabeto:");
    for (int s = 0; s < a->n_sim; s++) fprintf(f, " %c", a->alfa[s]);
    fprintf(f, "\nestados:");
    txt_conjunto(f, a, conj_todos(a->n_est));
    fprintf(f, "\niniciais:");
    txt_conjunto(f, a, a->ini);
    fprintf(f, "\nfinais:");
    txt_conjunto(f, a, a->fin);
    fprintf(f, "\n");
    txt_transicoes(f, a);
    return fecha(f, arq);
}

/* ---------- .dot (Graphviz) ---------- */

/* Nome entre aspas, escapando " e \ (nomes como {q0,q1} precisam das aspas). */
static void dot_nome(FILE *f, const char *nome) {
    fputc('"', f);
    for (; *nome; nome++) {
        if (*nome == '"' || *nome == '\\') fputc('\\', f);
        fputc(*nome, f);
    }
    fputc('"', f);
}

/* Uma seta por par (q, d), com todos os simbolos juntos: "a,b". Lambda vira λ. */
static void dot_setas(FILE *f, const Automato *a, int q) {
    for (int d = 0; d < a->n_est; d++) {
        char rotulo[4 * (MAX_SIM + 1)] = "";
        for (int s = 0; s <= LAMBDA; s++) {
            if (!coluna_valida(a, s) || !CONJ_TEM(a->delta[q][s], d)) continue;
            if (rotulo[0]) strcat(rotulo, ",");
            if (s == LAMBDA) strcat(rotulo, "\xCE\xBB");          /* λ em UTF-8 */
            else strncat(rotulo, &a->alfa[s], 1);
        }
        if (!rotulo[0]) continue;
        fprintf(f, "  ");
        dot_nome(f, a->nome[q]);
        fprintf(f, " -> ");
        dot_nome(f, a->nome[d]);
        fprintf(f, " [label=\"%s\"];\n", rotulo);
    }
}

/* Salva em .dot (Graphviz): o inicial recebe uma seta de entrada e os finais viram circulo duplo. */
int auto_salva_dot(const Automato *a, const char *arq) {
    FILE *f = abre(arq);
    if (!f) return 1;
    fprintf(f, "digraph AF {\n  rankdir=LR;\n  node [shape=circle];\n");
    for (int q = 0; q < a->n_est; q++) {
        if (CONJ_TEM(a->ini, q)) {                 /* seta "do nada" para cada inicial */
            fprintf(f, "  __ini%d [shape=point];\n  __ini%d -> ", q, q);
            dot_nome(f, a->nome[q]);
            fprintf(f, ";\n");
        }
        fprintf(f, "  ");
        dot_nome(f, a->nome[q]);
        fprintf(f, " [shape=%s];\n", CONJ_TEM(a->fin, q) ? "doublecircle" : "circle");
    }
    for (int q = 0; q < a->n_est; q++) dot_setas(f, a, q);
    fprintf(f, "}\n");
    return fecha(f, arq);
}

/* ---------- .jff (JFLAP) ---------- */

/* Texto com os caracteres especiais do XML escapados. */
static void xml_texto(FILE *f, const char *s, size_t n) {
    for (size_t i = 0; i < n && s[i]; i++)
        switch (s[i]) {
        case '&': fputs("&amp;", f); break;
        case '<': fputs("&lt;", f); break;
        case '>': fputs("&gt;", f); break;
        case '"': fputs("&quot;", f); break;
        default:  fputc(s[i], f);
        }
}

/* <state> com posicao em grade (6 por linha) para nao ficarem empilhados no JFLAP. */
static void jff_estado(FILE *f, const Automato *a, int q) {
    fprintf(f, "\t\t<state id=\"%d\" name=\"", q);
    xml_texto(f, a->nome[q], TAM_NOME);
    fprintf(f, "\">\n\t\t\t<x>%d.0</x>\n\t\t\t<y>%d.0</y>\n", 100 + 150 * (q % 6), 100 + 150 * (q / 6));
    if (CONJ_TEM(a->ini, q)) fprintf(f, "\t\t\t<initial/>\n");
    if (CONJ_TEM(a->fin, q)) fprintf(f, "\t\t\t<final/>\n");
    fprintf(f, "\t\t</state>\n");
}

/* Uma <transition> por destino; lambda e <read/> vazio. */
static void jff_transicoes(FILE *f, const Automato *a, int q) {
    for (int s = 0; s <= LAMBDA; s++)
        for (int d = 0; coluna_valida(a, s) && d < a->n_est; d++) {
            if (!CONJ_TEM(a->delta[q][s], d)) continue;
            fprintf(f, "\t\t<transition>\n\t\t\t<from>%d</from>\n\t\t\t<to>%d</to>\n", q, d);
            if (s == LAMBDA) fprintf(f, "\t\t\t<read/>\n");
            else {
                fprintf(f, "\t\t\t<read>");
                xml_texto(f, &a->alfa[s], 1);
                fprintf(f, "</read>\n");
            }
            fprintf(f, "\t\t</transition>\n");
        }
}

/* Salva em .jff (JFLAP). O JFLAP so aceita 1 estado inicial: com varios, recusa e manda usar o item 1 antes. */
int auto_salva_jff(const Automato *a, const char *arq) {
    FILE *f;
    if (conj_conta(a->ini) > 1) {
        fprintf(stderr, "%s: o JFLAP aceita so 1 estado inicial; converta antes com o item 1\n", arq);
        return 1;
    }
    if (!(f = abre(arq))) return 1;
    fprintf(f, "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n");
    fprintf(f, "<structure>\n\t<type>fa</type>\n\t<automaton>\n");
    for (int q = 0; q < a->n_est; q++) jff_estado(f, a, q);
    for (int q = 0; q < a->n_est; q++) jff_transicoes(f, a, q);
    fprintf(f, "\t</automaton>\n</structure>\n");
    return fecha(f, arq);
}

/* ---------- .json ---------- */

/* Escreve string JSON com escape de aspas, barras e caracteres de controle. */
static void json_str(FILE *f, const char *s) {
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') { fputc('\\', f); fputc(*s, f); }
        else if (*s == '\n') fputs("\\n", f);
        else if (*s == '\r') fputs("\\r", f);
        else if (*s == '\t') fputs("\\t", f);
        else fputc(*s, f);
    }
    fputc('"', f);
}

/* Escreve um conjunto de estados em formato JSON: ["q0", "q1"]. */
static void json_conjunto(FILE *f, const Automato *a, Conj c) {
    int prim = 1;
    fputc('[', f);
    for (int q = 0; q < a->n_est; q++) {
        if (CONJ_TEM(c, q)) {
            if (!prim) fputs(", ", f);
            json_str(f, a->nome[q]);
            prim = 0;
        }
    }
    fputc(']', f);
}

/* Escreve a lista de transicoes no formato [origem, destino, simbolo]. */
static void json_transicoes(FILE *f, const Automato *a) {
    int prim = 1;
    fprintf(f, "    \"transicoes\": [\n");
    for (int q = 0; q < a->n_est; q++) {
        for (int s = 0; s <= LAMBDA; s++) {
            if (!coluna_valida(a, s) || !a->delta[q][s]) continue;
            for (int d = 0; d < a->n_est; d++) {
                if (!CONJ_TEM(a->delta[q][s], d)) continue;
                if (!prim) fprintf(f, ",\n");
                fprintf(f, "      [");
                json_str(f, a->nome[q]);
                fprintf(f, ", ");
                json_str(f, a->nome[d]);
                fprintf(f, ", ");
                json_str(f, (char[2]){simbolo(a, s), '\0'});
                fputc(']', f);
                prim = 0;
            }
        }
    }
    fprintf(f, "\n    ]");
}

/* Escreve a secao opcional de palavras-teste do automato. */
static void json_palavras_teste(FILE *f, const PalavrasTeste *t) {
    if (!t || (t->n_aceitas == 0 && t->n_rejeitadas == 0)) return;
    fprintf(f, ",\n    \"palavras-teste\": {\n      \"aceitas\": [");
    for (int i = 0; i < t->n_aceitas; i++) {
        if (i > 0) fputs(", ", f);
        json_str(f, t->aceitas[i]);
    }
    fprintf(f, "],\n      \"rejeitadas\": [");
    for (int i = 0; i < t->n_rejeitadas; i++) {
        if (i > 0) fputs(", ", f);
        json_str(f, t->rejeitadas[i]);
    }
    fprintf(f, "]\n    }");
}

/* Salva o automato em arquivo JSON com nome da chave e palavras-teste. */
int auto_salva_json_com_testes(const Automato *a, const char *arq,
                               const char *nome, const PalavrasTeste *testes) {
    FILE *f = abre(arq);
    if (!f) return 1;
    if (!nome || !*nome) nome = "automato1";
    fprintf(f, "{\n  ");
    json_str(f, nome);
    fprintf(f, ": {\n    \"alfabeto\": [");
    for (int s = 0; s < a->n_sim; s++) {
        if (s > 0) fputs(", ", f);
        json_str(f, (char[2]){a->alfa[s], '\0'});
    }
    fprintf(f, "],\n    \"estados\": ");
    json_conjunto(f, a, conj_todos(a->n_est));
    fprintf(f, ",\n    \"estados-iniciais\": ");
    json_conjunto(f, a, a->ini);
    fprintf(f, ",\n    \"estados-finais\": ");
    json_conjunto(f, a, a->fin);
    fprintf(f, ",\n");
    json_transicoes(f, a);
    json_palavras_teste(f, testes);
    fprintf(f, "\n  }\n}\n");
    return fecha(f, arq);
}

/* Salva o automato em formato JSON usando chave padrao. */
int auto_salva_json(const Automato *a, const char *arq) {
    return auto_salva_json_com_testes(a, arq, "automato1", NULL);
}
