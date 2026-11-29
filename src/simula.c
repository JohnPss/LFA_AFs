#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "simula.h"
#include "conv.h"

/* Reune os destinos de todos os estados ativos ao consumir um simbolo. */
static Conj avanca(const Automato *a, Conj atual, int simbolo) {
    Conj proximos = CONJ_VAZIO;
    for (CONJ_CADA(q, atual)) {
        if (q >= a->n_est) break;
        conj_une(&proximos, a->delta[q][simbolo]);
    }
    return proximos;
}

/* Aceita se algum caminho terminar em estado final apos consumir a palavra. */
int aceita(const Automato *a, const char *palavra) {
    Conj atual = fecho_lambda(a, a->ini);
    for (const char *p = palavra; *p; p++) {
        int simbolo = auto_indice_simbolo(a, *p);
        if (simbolo < 0) {
            return 0;
        }
        atual = fecho_lambda(a, avanca(a, atual, simbolo));
        if (conj_e_vazio(atual)) return 0;
    }
    return conj_intersecta(atual, a->fin);
}

/* ---------- saida em colunas ---------- */

#define COL_PALAVRA 14      /* largura da coluna da palavra (palavras maiores so empurram o resto) */
#define COL_RESULT  11      /* "REJEITADA" + folga */

static const char *resultado_txt(int r) { return r ? "ACEITA" : "REJEITADA"; }

/* "  palavra      " : a palavra (ou "(vazia)") indentada e completada ate a coluna seguinte.
 * `marca` e o texto original quando ele representa a vazia ("&", "ε"), para mostrar "& (vazia)". */
static void imprime_palavra(const char *palavra, const char *marca) {
    char buf[1100];
    if (!palavra[0]) snprintf(buf, sizeof buf, "%s%s(vazia)", marca ? marca : "", marca ? " " : "");
    else snprintf(buf, sizeof buf, "%s", palavra);
    printf("  %s", buf);
    for (int k = texto_largura(buf); k < COL_PALAVRA; k++) putchar(' ');
    fputs("  ", stdout);
}

/* Celula de texto com largura fixa (ACEITA/REJEITADA). */
static void imprime_celula(const char *s, int w) {
    printf("%-*s", w, s);
}

/* Totalizador: "Total: 7 palavras · 3 aceitas · 4 rejeitadas". */
static void imprime_total(int aceitas, int rejeitadas) {
    int n = aceitas + rejeitadas;
    printf("Total: %d palavra%s · %d aceita%s · %d rejeitada%s\n", n, n == 1 ? "" : "s",
           aceitas, aceitas == 1 ? "" : "s", rejeitadas, rejeitadas == 1 ? "" : "s");
}

/* Executa um lote de testes (aceitas ou rejeitadas) e contabiliza acertos. */
static int testa_lote(const Automato *a, const char palavras[][TAM_PALAVRA], int n,
                      int esperado_aceita, int *passou) {
    for (int i = 0; i < n; i++) {
        int r = aceita(a, palavras[i]);
        int ok = (r == esperado_aceita);
        if (ok) (*passou)++;
        imprime_palavra(palavras[i], NULL);
        imprime_celula(resultado_txt(esperado_aceita), COL_RESULT);
        fputs(" ", stdout);
        imprime_celula(resultado_txt(r), COL_RESULT);
        printf(" %s\n", ok ? "ok" : "FALHOU");
    }
    return n;
}

/* Testa as palavras-teste do automato exibindo esperado vs obtido. */
int testa_palavras_automato(const Automato *a, const PalavrasTeste *t) {
    int total = 0, passou = 0;
    if (!t || (t->n_aceitas == 0 && t->n_rejeitadas == 0)) {
        puts("Este autômato não tem palavras-teste cadastradas.");
        return 0;
    }
    imprime_palavra("Palavra", NULL);
    imprime_celula("Esperado", COL_RESULT);
    fputs(" ", stdout);
    puts("Obtido");
    total += testa_lote(a, t->aceitas, t->n_aceitas, 1, &passou);
    total += testa_lote(a, t->rejeitadas, t->n_rejeitadas, 0, &passou);
    printf("\nResultado: %d/%d palavras-teste corretas.\n", passou, total);
    return total - passou;
}

/* Le uma linha completa; se exceder o buffer, descarta o resto e avisa. */
static int le_palavra(FILE *entrada, char palavra[1024], int *truncou) {
    size_t n;
    int c;
    *truncou = 0;
    if (!fgets(palavra, 1024, entrada)) return ferror(entrada) ? -1 : 0;
    n = strlen(palavra);
    if (n && palavra[n - 1] == '\n') palavra[--n] = '\0';
    else if (n == 1023) {
        c = fgetc(entrada);
        if (c == '\r') {
            int seguinte = fgetc(entrada);
            if (seguinte == '\n') c = '\n';
            else if (seguinte != EOF) c = seguinte;
            else if (!ferror(entrada)) c = '\r';
        }
        if (c != '\n' && c != EOF) {
            *truncou = 1;
            while ((c = fgetc(entrada)) != '\n' && c != EOF) {}
        }
        if (ferror(entrada)) return -1;
    }
    if (n && palavra[n - 1] == '\r') palavra[n - 1] = '\0';
    return 1;
}

/* Primeiro simbolo da palavra fora do alfabeto, como nota curta: "(símbolo 'z' fora do
 * alfabeto)". Devolve 0 se todos os simbolos pertencem ao alfabeto. */
static int nota_simbolo_invalido(const Automato *a, const char *palavra, char *nota, size_t tam) {
    for (const unsigned char *p = (const unsigned char *)palavra; *p; p++) {
        if (auto_indice_simbolo(a, (char)*p) >= 0) continue;
        if (isprint(*p)) snprintf(nota, tam, "  (símbolo '%c' fora do alfabeto)", *p);
        else snprintf(nota, tam, "  (símbolo 0x%02X fora do alfabeto)", *p);
        return 1;
    }
    nota[0] = '\0';
    return 0;
}

/* Uma linha de resultado: palavra, ACEITA/REJEITADA e as notas (simbolo invalido, corte).
 * Devolve 1 se a palavra foi aceita. */
static int linha_resultado(const Automato *a, const char *palavra, const char *marca, int truncou) {
    char nota[64];
    int r = aceita(a, palavra);
    nota_simbolo_invalido(a, palavra, nota, sizeof nota);
    imprime_palavra(palavra, marca);
    if (!nota[0] && !truncou) puts(resultado_txt(r));
    else {
        imprime_celula(resultado_txt(r), COL_RESULT - 2);
        printf("%s%s\n", nota, truncou ? "  (cortada em 1023 caracteres)" : "");
    }
    return r;
}

/* Linha que representa a palavra vazia: "&", "ε" ou "λ" sozinhos (a linha vazia ja e vazia).
 * Nenhum deles pode ser simbolo do alfabeto ('&' e reservado; os outros tem 2 bytes).
 * Devolve a propria marca (para mostrar "& (vazia)") ou NULL se a linha nao e uma marca. */
static const char *marca_vazia(const char *palavra) {
    static const char *marcas[] = { "&", "ε", "λ" };
    for (int i = 0; i < 3; i++)
        if (strcmp(palavra, marcas[i]) == 0) return marcas[i];
    return NULL;
}

/* Testa uma linha lida (terminal ou arquivo), imprime o resultado e conta. */
static void testa_linha(const Automato *a, char *palavra, int truncou, int *aceitas, int *rejeitadas) {
    const char *marca = marca_vazia(palavra);
    if (marca) palavra[0] = '\0';
    if (linha_resultado(a, palavra, marca, truncou)) (*aceitas)++;
    else (*rejeitadas)++;
}

/* Testa palavras digitadas; Enter, "&" ou "ε" representam a palavra vazia e :sair encerra.
 * Cabecalho curto uma vez so; cada resposta sai logo abaixo da palavra, em coluna. */
void testa_terminal(const Automato *a) {
    char palavra[1024];
    int lido, truncou, aceitas = 0, rejeitadas = 0;
    printf("Alfabeto {");
    for (int s = 0; s < a->n_sim; s++) printf("%s%c", s ? ", " : "", a->alfa[s]);
    puts("} · Enter, & ou ε = palavra vazia · :sair para voltar\n");
    while (1) {
        fputs("> ", stdout);
        fflush(stdout);
        lido = le_palavra(stdin, palavra, &truncou);
        if (lido <= 0) {
            if (lido < 0) fprintf(stderr, "Erro ao ler o terminal.\n");
            else putchar('\n');
            break;
        }
        io_eco(palavra);
        if (!truncou && strcmp(palavra, ":sair") == 0) break;
        testa_linha(a, palavra, truncou, &aceitas, &rejeitadas);
    }
    if (aceitas + rejeitadas > 0) {
        putchar('\n');
        imprime_total(aceitas, rejeitadas);
    }
}

/* Testa uma palavra por linha (linha vazia, "&" ou "ε" = palavra vazia) e devolve erro
 * se o arquivo nao puder ser lido. Uma linha por palavra, em colunas, e o total no fim. */
int testa_arquivo(const Automato *a, const char *arq) {
    FILE *f = fopen(arq, "r");
    char palavra[1024];
    int lido, truncou, aceitas = 0, rejeitadas = 0;
    if (!f) {
        fprintf(stderr, "%s: não foi possível abrir o arquivo de palavras\n", arq);
        return 1;
    }
    while ((lido = le_palavra(f, palavra, &truncou)) > 0)
        testa_linha(a, palavra, truncou, &aceitas, &rejeitadas);
    if (lido < 0) fprintf(stderr, "%s: erro ao ler o arquivo de palavras\n", arq);
    if (fclose(f) != 0) {
        fprintf(stderr, "%s: erro ao fechar o arquivo de palavras\n", arq);
        return 1;
    }
    if (lido < 0) return 1;
    if (aceitas + rejeitadas > 0) putchar('\n');
    imprime_total(aceitas, rejeitadas);
    return 0;
}
