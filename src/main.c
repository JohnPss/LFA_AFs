/* main.c - menu interativo e modos nao interativos. Dono: P1.
 * Modos nao interativos (usados nos testes e no CI):
 *   bin/lfa --selftest            verifica que o binario roda
 *   bin/lfa --mostra <arquivo>    le o automato e imprime a tabela
 * Sem argumentos: menu. Ele guarda uma lista de automatos (carregados ou
 * gerados); cada operacao escolhe os automatos pelo indice na lista e o
 * resultado entra no fim dela. Toda entrada do usuario e lida com fgets. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "automato.h"
#include "io.h"
#include "conv.h"
#include "minimiza.h"
#include "produto.h"
#include "simula.h"
#include "exporta.h"

#define MAX_LISTA 32    /* automatos guardados no menu */
#define TAM_ENTRADA 256 /* linha digitada pelo usuario */

typedef int (*Unaria)(const Automato *in, Automato *out);
typedef int (*Binaria)(const Automato *a, const Automato *b, Automato *out);

/* static: 32 automatos de ~11 KB ficam fora da pilha */
static Automato lista[MAX_LISTA];
static char origem[MAX_LISTA][TAM_ENTRADA];     /* arquivo ou operacao que gerou */
static int n_lista = 0;

/* ---------- leitura do teclado ---------- */

/* Mostra msg e le uma linha sem o '\n' (o resto de uma linha longa e descartado).
 * Retorna 0 no fim da entrada (Ctrl-D ou fim do arquivo redirecionado). */
static int le_linha(const char *msg, char *buf, int tam) {
    size_t n;
    printf("%s", msg);
    fflush(stdout);
    if (!fgets(buf, tam, stdin)) return 0;
    n = strcspn(buf, "\n");
    if (buf[n] == '\n') buf[n] = '\0';
    else { int c; while ((c = getchar()) != '\n' && c != EOF) {} }
    buf[strcspn(buf, "\r")] = '\0';
    return 1;
}

/* Pergunta s/n; qualquer coisa diferente de 's' conta como nao. */
static int pergunta_sim(const char *msg) {
    char buf[TAM_ENTRADA];
    return le_linha(msg, buf, sizeof buf) && tolower((unsigned char)buf[0]) == 's';
}

/* ---------- lista de automatos ---------- */

/* Tipo do automato, para a listagem. */
static const char *tipo(const Automato *a) {
    if (conj_conta(a->ini) > 1) return "varios iniciais";
    for (int q = 0; q < a->n_est; q++)
        if (a->delta[q][LAMBDA]) return "AFN-lambda";
    if (!auto_e_afd(a)) return "AFN";
    return auto_e_completo(a) ? "AFD completo" : "AFD incompleto";
}

static void lista_imprime(void) {
    for (int i = 0; i < n_lista; i++)
        printf("  [%d] %-16s %2d estados  %s\n", i, tipo(&lista[i]), lista[i].n_est, origem[i]);
}

/* Lista cheia? Avisa antes de rodar a operacao, para nao perder o resultado. */
static int lista_cheia(void) {
    if (n_lista < MAX_LISTA) return 0;
    printf("Lista cheia (%d automatos). Reinicie o programa para liberar espaco.\n", MAX_LISTA);
    return 1;
}

/* Poe o automato no fim da lista e imprime a tabela dele. */
static int adiciona(const Automato *a, const char *de) {
    int i = n_lista++;
    lista[i] = *a;
    snprintf(origem[i], TAM_ENTRADA, "%s", de);
    printf("\n[%d] %s - %s\n", i, tipo(a), origem[i]);
    auto_imprime(a);
    return i;
}

/* Pede um indice da lista; -1 se nao for um numero entre 0 e n_lista-1. */
static int escolhe(const char *qual) {
    char buf[TAM_ENTRADA], msg[64], *fim;
    long i;
    snprintf(msg, sizeof msg, "Automato %s(0-%d): ", qual, n_lista - 1);
    if (!le_linha(msg, buf, sizeof buf)) return -1;
    i = strtol(buf, &fim, 10);      /* strtol (e nao atoi/scanf) detecta lixo e numero gigante */
    while (isspace((unsigned char)*fim)) fim++;
    if (fim == buf || *fim != '\0' || i < 0 || i >= n_lista) {
        puts("Indice invalido.");
        return -1;
    }
    return (int)i;
}

/* Lista vazia nao tem o que escolher: avisa e mostra a lista quando ha algo. */
static int lista_pronta(void) {
    if (n_lista == 0) {
        puts("Lista vazia: carregue um automato com a opcao 1.");
        return 0;
    }
    lista_imprime();
    return 1;
}

/* Operacoes que exigem AFD avisam como converter. */
static int exige_afd(int i) {
    if (auto_e_afd(&lista[i])) return 1;
    printf("[%d] nao e AFD (%s). Converta antes com a opcao 4 (AFN -> AFD).\n", i, tipo(&lista[i]));
    return 0;
}

/* ---------- opcoes do menu ---------- */

/* Salva lista[i]; o formato sai do final do nome: .txt, .dot (Graphviz) ou .jff (JFLAP). */
static void exporta(int i) {
    char arq[TAM_ENTRADA];
    const char *ext;
    int r;
    if (!le_linha("Arquivo de saida (.txt, .dot ou .jff): ", arq, sizeof arq) || !arq[0]) return;
    ext = strrchr(arq, '.');
    if (!ext) ext = "";
    if (strcmp(ext, ".txt") == 0) r = auto_salva_txt(&lista[i], arq);
    else if (strcmp(ext, ".dot") == 0) r = auto_salva_dot(&lista[i], arq);
    else if (strcmp(ext, ".jff") == 0) r = auto_salva_jff(&lista[i], arq);
    else {
        puts("Use um nome terminado em .txt, .dot ou .jff.");
        return;
    }
    if (r == 0) printf("Salvo em %s\n", arq);
}

/* Guarda o resultado de uma operacao e oferece exportar. */
static void resultado(const Automato *r, const char *de) {
    int i = adiciona(r, de);
    if (pergunta_sim("Exportar este automato? (s/n): ")) exporta(i);
}

/* Opcao 1: le um .txt (formato no README) e poe na lista. */
static void op_carregar(void) {
    char arq[TAM_ENTRADA];
    Automato a;
    if (lista_cheia() || !le_linha("Arquivo .txt: ", arq, sizeof arq) || !arq[0]) return;
    if (auto_le(arq, &a) == 0) adiciona(&a, arq);  /* se falhar, auto_le ja disse onde */
}

/* Opcoes 2, 3, 4, 5 e 9: um automato de entrada, um de saida. */
static void op_unaria(const char *nome, Unaria f, int so_afd) {
    char de[TAM_ENTRADA];
    Automato r;
    int i;
    if (lista_cheia() || !lista_pronta() || (i = escolhe("")) < 0) return;
    if (so_afd && !exige_afd(i)) return;
    if (f(&lista[i], &r) != 0) {
        printf("%s: operacao nao concluida.\n", nome);
        return;
    }
    snprintf(de, sizeof de, "%s([%d])", nome, i);
    resultado(&r, de);
}

/* Opcoes 6, 7 e 8: dois AFDs, A e B. */
static void op_binaria(const char *nome, Binaria f) {
    char de[TAM_ENTRADA];
    Automato r;
    int a, b;
    if (lista_cheia() || !lista_pronta() || (a = escolhe("A ")) < 0 || (b = escolhe("B ")) < 0) return;
    if (!exige_afd(a) || !exige_afd(b)) return;
    if (f(&lista[a], &lista[b], &r) != 0) {
        printf("%s: operacao nao concluida.\n", nome);
        return;
    }
    snprintf(de, sizeof de, "%s([%d], [%d])", nome, a, b);
    resultado(&r, de);
}

/* Opcao T: testa palavras pelo terminal ou por um arquivo (uma palavra por linha). */
static void op_testar(void) {
    char buf[TAM_ENTRADA];
    int i;
    if (!lista_pronta() || (i = escolhe("")) < 0) return;
    if (!le_linha("Pelo terminal ou por arquivo? (t/a): ", buf, sizeof buf)) return;
    if (tolower((unsigned char)buf[0]) == 't') testa_terminal(&lista[i]);
    else if (tolower((unsigned char)buf[0]) == 'a') {
        if (le_linha("Arquivo de palavras: ", buf, sizeof buf)) testa_arquivo(&lista[i], buf);
    } else puts("Responda t ou a.");
}

/* Opcao E: exporta um automato da lista. */
static void op_exportar(void) {
    int i;
    if (lista_pronta() && (i = escolhe("")) >= 0) exporta(i);
}

/* Opcao M: mostra a tabela de um automato da lista. */
static void op_mostrar(void) {
    int i;
    if (!lista_pronta() || (i = escolhe("")) < 0) return;
    printf("\n[%d] %s - %s\n", i, tipo(&lista[i]), origem[i]);
    auto_imprime(&lista[i]);
}

static void menu_imprime(void) {
    puts("\n========================= LFA_AFs =========================");
    puts(" 1) Carregar automato (.txt)        6) Uniao          (AFD-2)");
    puts(" 2) Varios iniciais -> AFN-lambda   7) Intersecao     (AFD-2)");
    puts(" 3) AFN-lambda -> AFN               8) Subtracao A-B  (AFD-2)");
    puts(" 4) AFN -> AFD                      9) Complemento    (AFD-1)");
    puts(" 5) Minimizar AFD                   T) Testar palavras");
    puts(" E) Exportar (.txt, .dot, .jff)     M) Mostrar automato");
    puts(" L) Listar automatos                0) Sair");
}

/* Opcao digitada: 1 caractere (espacos em volta sao ignorados), em maiuscula; 0 se nao for isso. */
static int le_opcao(const char *linha) {
    char op, sobra;
    if (sscanf(linha, " %c %c", &op, &sobra) != 1) return 0;
    return toupper((unsigned char)op);
}

/* Chama a funcao da opcao; os nomes passados sao os das funcoes que fazem o trabalho. */
static int executa(int op) {
    switch (op) {
    case '1': op_carregar(); break;
    case '2': op_unaria("multi_ini_para_afnlambda", multi_ini_para_afnlambda, 0); break;
    case '3': op_unaria("afnlambda_para_afn", afnlambda_para_afn, 0); break;
    case '4': op_unaria("afn_para_afd", afn_para_afd, 0); break;
    case '5': op_unaria("afd_minimiza", afd_minimiza, 1); break;
    case '6': op_binaria("afd_uniao", afd_uniao); break;
    case '7': op_binaria("afd_intersecao", afd_intersecao); break;
    case '8': op_binaria("afd_subtracao", afd_subtracao); break;
    case '9': op_unaria("afd_complemento", afd_complemento, 1); break;
    case 'T': op_testar(); break;
    case 'E': op_exportar(); break;
    case 'M': op_mostrar(); break;
    case 'L': (void)lista_pronta(); break;
    default: return 0;
    }
    return 1;
}

/* Laco do menu: termina com 0 ou no fim da entrada. */
static void menu(void) {
    char linha[TAM_ENTRADA];
    int op;
    for (;;) {
        menu_imprime();
        if (!le_linha("Opcao: ", linha, sizeof linha)) { putchar('\n'); break; }
        if ((op = le_opcao(linha)) == '0') break;
        if (!executa(op)) puts("Opcao invalida.");
    }
}

/* Le e imprime um automato; retorna 0 se o arquivo e valido. */
static int mostra(const char *arq) {
    Automato a;
    if (auto_le(arq, &a) != 0) return 1;
    auto_imprime(&a);
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) { puts("selftest ok"); return 0; }
    if (argc > 2 && strcmp(argv[1], "--mostra") == 0) return mostra(argv[2]);
    if (argc > 1) {
        puts("uso: bin/lfa                     (menu)");
        puts("     bin/lfa --mostra <arquivo>  (imprime a tabela do automato)");
        return 1;
    }
    menu();
    return 0;
}
