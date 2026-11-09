#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "simula.h"
#include "conv.h"

/* Reune os destinos de todos os estados ativos ao consumir um simbolo. */
static Conj avanca(const Automato *a, Conj atual, int simbolo) {
    Conj proximos = CONJ_VAZIO;
    for (int q = 0; q < a->n_est; q++)
        if (CONJ_TEM(atual, q)) proximos |= a->delta[q][simbolo];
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
        if (atual == CONJ_VAZIO) return 0;
    }
    return (atual & a->fin) != CONJ_VAZIO;
}

/* Executa um lote de testes (aceitas ou rejeitadas) e contabiliza acertos. */
static int testa_lote(const Automato *a, const char palavras[][TAM_PALAVRA], int n,
                      int esperado_aceita, int *passou) {
    for (int i = 0; i < n; i++) {
        int r = aceita(a, palavras[i]);
        int ok = (r == esperado_aceita);
        if (ok) (*passou)++;
        printf("Palavra \"%s\": esperado %s, obtido %s [%s]\n",
               palavras[i], esperado_aceita ? "ACEITA" : "REJEITA",
               r ? "ACEITA" : "REJEITA", ok ? "OK" : "FALHOU");
    }
    return n;
}

/* Testa as palavras-teste do automato exibindo esperado vs obtido. */
int testa_palavras_automato(const Automato *a, const PalavrasTeste *t) {
    int total = 0, passou = 0;
    if (!t || (t->n_aceitas == 0 && t->n_rejeitadas == 0)) {
        puts("Nenhuma palavra-teste cadastrada para este automato.");
        return 0;
    }
    puts("--- Teste automatico de palavras ---");
    total += testa_lote(a, t->aceitas, t->n_aceitas, 1, &passou);
    total += testa_lote(a, t->rejeitadas, t->n_rejeitadas, 0, &passou);
    printf("Resultado: %d/%d testes passaram.\n", passou, total);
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

/* Distingue rejeicao normal de simbolo que nao pertence ao alfabeto. */
static void avisa_simbolo_invalido(const Automato *a, const char *palavra) {
    for (const unsigned char *p = (const unsigned char *)palavra; *p; p++) {
        if (auto_indice_simbolo(a, (char)*p) >= 0) continue;
        if (isprint(*p)) printf("Aviso: simbolo '%c' fora do alfabeto.\n", *p);
        else printf("Aviso: simbolo 0x%02X fora do alfabeto.\n", *p);
        return;
    }
}

/* Testa palavras digitadas; Enter representa epsilon e :sair encerra. */
void testa_terminal(const Automato *a) {
    char palavra[1024];
    int lido, truncou;
    while (1) {
        printf("Palavra (vazia = epsilon, :sair para sair): ");
        fflush(stdout);
        lido = le_palavra(stdin, palavra, &truncou);
        if (lido <= 0) {
            if (lido < 0) fprintf(stderr, "Erro ao ler o terminal.\n");
            return;
        }
        if (truncou) puts("Aviso: palavra truncada para 1023 caracteres.");
        if (!truncou && strcmp(palavra, ":sair") == 0) return;
        avisa_simbolo_invalido(a, palavra);
        printf("%s\n", aceita(a, palavra) ? "ACEITA" : "REJEITADA");
    }
}

/* Testa uma palavra por linha e devolve erro se o arquivo nao puder ser lido. */
int testa_arquivo(const Automato *a, const char *arq) {
    FILE *f = fopen(arq, "r");
    char palavra[1024];
    int lido, truncou, aceitas = 0, rejeitadas = 0;
    if (!f) {
        fprintf(stderr, "%s: nao foi possivel abrir o arquivo de palavras\n", arq);
        return 1;
    }
    while ((lido = le_palavra(f, palavra, &truncou)) > 0) {
        int r = aceita(a, palavra);
        if (truncou) puts("Aviso: palavra truncada para 1023 caracteres.");
        avisa_simbolo_invalido(a, palavra);
        printf("\"%s\" -> %s\n", palavra, r ? "ACEITA" : "REJEITADA");
        if (r) aceitas++;
        else rejeitadas++;
    }
    if (lido < 0) fprintf(stderr, "%s: erro ao ler o arquivo de palavras\n", arq);
    if (fclose(f) != 0) {
        fprintf(stderr, "%s: erro ao fechar o arquivo de palavras\n", arq);
        return 1;
    }
    if (lido < 0) return 1;
    printf("%d aceitas, %d rejeitadas\n", aceitas, rejeitadas);
    return 0;
}
