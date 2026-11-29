/* main.c - menu interativo e modos nao interativos. Dono: P1.
 * Modos nao interativos (usados nos testes e no CI):
 *   bin/lfa --selftest            verifica que o binario roda
 *   bin/lfa --mostra <arq.json>   le os automatos e imprime as tabelas
 * Sem argumentos: menu. Ele guarda uma lista de automatos (carregados ou
 * gerados); cada operacao escolhe os automatos pelo indice na lista e o
 * resultado entra no fim dela. Toda entrada do usuario e lida com fgets.
 * Automatos entram so por .json; exportacoes vao sempre para a pasta output/
 * (criada se faltar; a variavel de ambiente LFA_SAIDA troca a pasta, usado nos testes). */
#define _POSIX_C_SOURCE 200809L   /* mkdir() do POSIX, para criar a pasta de saida */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <dirent.h>
#ifdef _WIN32
#include <direct.h>
#define cria_pasta(p) _mkdir(p)
#else
#include <sys/stat.h>
#define cria_pasta(p) mkdir((p), 0755)
#endif
#include "automato.h"
#include "io.h"
#include "conv.h"
#include "minimiza.h"
#include "produto.h"
#include "simula.h"
#include "exporta.h"

#define MAX_LISTA 32    /* automatos guardados no menu */
#define TAM_ENTRADA 256 /* linha digitada pelo usuario */
#define PASTA_SAIDA "output"

typedef int (*Unaria)(const Automato *in, Automato *out);
typedef int (*Binaria)(const Automato *a, const Automato *b, Automato *out);

/* static: 32 automatos de ~280 KB ficam fora da pilha */
static Automato lista[MAX_LISTA];
static Automato carga[IO_MAX_AUTOS];            /* buffer de leitura de arquivo (opcao 1 e --mostra) */
static char origem[MAX_LISTA][TAM_ENTRADA];     /* arquivo ou operacao que gerou */
static PalavrasTeste testes[MAX_LISTA];         /* palavras-teste de cada automato */
static int n_lista = 0;

/* ---------- textos na tela ---------- */

#define LARG_TELA 80    /* nada passa de 80 colunas */

/* Titulo curto de cada tela, separado do menu por uma linha em branco. */
static void titulo(const char *t) {
    printf("\n--- %s ---\n", t);
}

/* Tipo do automato, para a listagem e os cabecalhos. */
static const char *tipo(const Automato *a) {
    if (conj_conta(a->ini) > 1) return "vários iniciais";
    if (auto_tem_lambda(a)) return "AFN-λ";
    if (!auto_e_afd(a)) return "AFN";
    return auto_e_completo(a) ? "AFD" : "AFD incompleto";
}

/* Informacao secundaria: "AFD · 2 estados". */
static void info(int i, char *buf, size_t tam) {
    snprintf(buf, tam, "%s · %d estado%s", tipo(&lista[i]), lista[i].n_est, lista[i].n_est == 1 ? "" : "s");
}

/* "[2] afd_uniao([0], [1]) — União de automato1 e automato2", cortado para caber na linha
 * depois de `ja` colunas ja ocupadas. */
static void rotulo(int i, int ja) {
    char ind[16];
    int w, wo = texto_largura(origem[i]);
    snprintf(ind, sizeof ind, "[%d] ", i);
    fputs(ind, stdout);
    w = LARG_TELA - 1 - ja - (int)strlen(ind);
    if (!lista[i].desc[0]) {
        texto_campo(origem[i], wo < w ? wo : w);
        return;
    }
    if (wo > w / 2) wo = w / 2;
    texto_campo(origem[i], wo);
    fputs(" — ", stdout);
    w -= wo + 3;
    texto_campo(lista[i].desc, texto_largura(lista[i].desc) < w ? texto_largura(lista[i].desc) : w);
}

/* Cabecalho de um automato (resultado, carga ou M): rotulo e, abaixo, "AFD · 4 estados". */
static void cabecalho(int i) {
    char buf[64];
    rotulo(i, 0);
    info(i, buf, sizeof buf);
    printf("\n    %s\n", buf);
}

/* Cabecalho e tabela de lista[i]. */
static void mostra_automato(int i) {
    putchar('\n');
    cabecalho(i);
    putchar('\n');
    auto_imprime_tabela(&lista[i]);
}

/* Nome curto de lista[i] para compor descricoes: a descricao, se houver, senao a origem. */
static const char *nome_curto(int i) {
    return lista[i].desc[0] ? lista[i].desc : origem[i];
}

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
    io_eco(buf);
    return 1;
}

/* Pergunta s/n; qualquer coisa diferente de 's' conta como nao. */
static int pergunta_sim(const char *msg) {
    char buf[TAM_ENTRADA];
    return le_linha(msg, buf, sizeof buf) && tolower((unsigned char)buf[0]) == 's';
}

/* A linha e so um inteiro (com sinal opcional e espacos em volta), mesmo fora da faixa? */
static int parece_numero(const char *buf) {
    while (isspace((unsigned char)*buf)) buf++;
    if (*buf == '-' || *buf == '+') buf++;
    if (!isdigit((unsigned char)*buf)) return 0;
    while (isdigit((unsigned char)*buf)) buf++;
    while (isspace((unsigned char)*buf)) buf++;
    return *buf == '\0';
}

/* Inteiro sozinho na linha (espacos em volta sao ignorados); -1 se nao for isso. */
static long numero(const char *buf) {
    char *fim;
    long i = strtol(buf, &fim, 10);     /* strtol (e nao atoi/scanf) detecta lixo e numero gigante */
    while (isspace((unsigned char)*fim)) fim++;
    if (fim == buf || *fim != '\0' || i < 0 || i > 1000000) return -1;
    return i;
}

/* Opcao digitada: 1 caractere (espacos em volta sao ignorados), em maiuscula; 0 se nao for isso. */
static int le_opcao(const char *linha) {
    char op, sobra;
    if (sscanf(linha, " %c %c", &op, &sobra) != 1) return 0;
    return toupper((unsigned char)op);
}

/* ---------- lista de automatos ---------- */

/* Lista os automatos de..ate-1 em colunas: indice, nome, descricao e "tipo · estados".
 * As larguras saem do que vai ser mostrado; descricoes longas sao cortadas com "…"
 * para a linha caber em 80 colunas. */
static void lista_imprime(int de, int ate) {
    char buf[64];
    int wn = 0, wd = 0, wi = 0;
    for (int i = de; i < ate; i++) {
        info(i, buf, sizeof buf);
        if (texto_largura(origem[i]) > wn) wn = texto_largura(origem[i]);
        if (texto_largura(lista[i].desc) > wd) wd = texto_largura(lista[i].desc);
        if (texto_largura(buf) > wi) wi = texto_largura(buf);
    }
    if (wn > 30) wn = 30;
    /* "  NN  " + nome + "  " + descricao + "  " + info  <= 79 */
    if (wd > 0) {
        int livre = LARG_TELA - 1 - 6 - wn - 2 - 2 - wi;
        if (livre < 12) {                       /* encolhe o nome (ate 8) para a descricao caber */
            wn -= 12 - livre;
            if (wn < 8) wn = 8;
            livre = LARG_TELA - 1 - 6 - wn - 2 - 2 - wi;
        }
        if (wd > livre) wd = livre;
    }
    for (int i = de; i < ate; i++) {
        printf("  %2d  ", i);
        texto_campo(origem[i], wn);
        fputs("  ", stdout);
        if (wd > 0) {
            texto_campo(lista[i].desc, wd);
            fputs("  ", stdout);
        }
        info(i, buf, sizeof buf);
        printf("%s\n", buf);
    }
}

/* Lista cheia? Avisa antes de rodar a operacao, para nao perder o resultado. */
static int lista_cheia(void) {
    if (n_lista < MAX_LISTA) return 0;
    printf("Memória cheia (%d autômatos). Reinicie o programa para liberar espaço.\n", MAX_LISTA);
    return 1;
}

/* Poe o automato no fim da lista (sem imprimir) e devolve o indice. */
static int adiciona(const Automato *a, const char *de) {
    int i = n_lista++;
    lista[i] = *a;
    snprintf(origem[i], TAM_ENTRADA, "%s", de);
    for (char *p = origem[i]; *p; p++)          /* \n, \t etc. no nome quebrariam a listagem */
        if ((unsigned char)*p < 0x20) *p = ' ';
    testes[i].n_aceitas = 0;
    testes[i].n_rejeitadas = 0;
    return i;
}

/* Pede um indice da lista; -1 se nao for um numero entre 0 e n_lista-1. */
static int pede_indice(const char *msg) {
    char buf[TAM_ENTRADA];
    long i;
    if (!le_linha(msg, buf, sizeof buf)) return -1;
    i = numero(buf);
    if (i < 0 || i >= n_lista) {
        printf("Índice inválido: escolha um número de 0 a %d.\n", n_lista - 1);
        return -1;
    }
    return (int)i;
}

/* Lista vazia nao tem o que escolher. */
static int lista_vazia(void) {
    if (n_lista > 0) return 0;
    puts("Nenhum autômato em memória: carregue um com a opção 1.");
    return 1;
}

/* Mostra a lista para o usuario escolher. */
static void lista_para_escolha(void) {
    puts("Autômatos em memória:");
    lista_imprime(0, n_lista);
    putchar('\n');
}

/* Escolhe um automato. Com um so em memoria usa ele direto (e, se `avisa`, diz qual foi);
 * senao lista e pergunta. -1 se a lista esta vazia ou o indice e invalido. */
static int escolhe_um(int avisa) {
    char msg[64];
    if (lista_vazia()) return -1;
    if (n_lista == 1) {
        if (avisa) {                            /* nome cortado com "…" para caber em 80 colunas */
            const char *fim = " (único em memória).";
            int w = LARG_TELA - 1 - texto_largura("Usando [0] ") - texto_largura(fim);
            fputs("Usando [0] ", stdout);
            texto_campo(nome_curto(0), texto_largura(nome_curto(0)) < w ? texto_largura(nome_curto(0)) : w);
            puts(fim);
        }
        return 0;
    }
    lista_para_escolha();
    snprintf(msg, sizeof msg, "Autômato (0-%d): ", n_lista - 1);
    return pede_indice(msg);
}

/* Operacoes que exigem AFD: diz por que o escolhido nao serve e como converter. */
static int exige_afd(int i) {
    const char *t = tipo(&lista[i]), *como;
    if (auto_e_afd(&lista[i])) return 1;
    if (conj_conta(lista[i].ini) > 1) como = "as opções 2, 3 e 4";
    else if (auto_tem_lambda(&lista[i])) como = "as opções 3 e 4";
    else como = "a opção 4 (AFN -> AFD)";
    printf("[%d] é %s, não AFD. Converta antes com %s.\n", i, t, como);
    return 0;
}

/* ---------- opcoes do menu ---------- */

/* Pasta onde as exportacoes sao gravadas: output/ (ou $LFA_SAIDA, se definida). */
static const char *pasta_saida(void) {
    const char *p = getenv("LFA_SAIDA");
    return p && *p ? p : PASTA_SAIDA;
}

/* Cria a pasta de saida se ainda nao existir; 0 = ok. */
static int garante_pasta(const char *pasta) {
    if (cria_pasta(pasta) == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "%s: não foi possível criar a pasta de saída\n", pasta);
    return 1;
}

/* Salva lista[i] em output/<nome>; o formato sai da extensao: .json, .dot ou .jff. */
static void exporta(int i) {
    char nome[TAM_ENTRADA], arq[2 * TAM_ENTRADA], msg[2 * TAM_ENTRADA];
    const char *ext, *pasta = pasta_saida();
    int r;
    snprintf(msg, sizeof msg, "Nome do arquivo (.json, .dot ou .jff; vai para %s/): ", pasta);
    if (!le_linha(msg, nome, sizeof nome) || !nome[0]) return;
    if (strchr(nome, '/') || strchr(nome, '\\')) {
        printf("Digite só o nome do arquivo (sem pastas); ele vai para %s/.\n", pasta);
        return;
    }
    ext = strrchr(nome, '.');
    if (!ext || (strcmp(ext, ".json") != 0 && strcmp(ext, ".dot") != 0 && strcmp(ext, ".jff") != 0)) {
        puts("Use um nome terminado em .json, .dot ou .jff.");
        return;
    }
    if (garante_pasta(pasta) != 0) return;
    snprintf(arq, sizeof arq, "%s/%s", pasta, nome);
    fflush(stdout);
    if (strcmp(ext, ".dot") == 0) r = auto_salva_dot(&lista[i], arq);
    else if (strcmp(ext, ".jff") == 0) r = auto_salva_jff(&lista[i], arq);
    else r = auto_salva_json_com_testes(&lista[i], arq, origem[i], &testes[i]);
    if (r == 0) printf("Salvo em %s\n", arq);
}

/* Guarda o resultado de uma operacao, mostra a tabela e oferece exportar. */
static void resultado(Automato *r, const char *de, const char *desc) {
    auto_define_desc(r, desc);
    int i = adiciona(r, de);
    mostra_automato(i);
    putchar('\n');
    if (pergunta_sim("Exportar este autômato? (s/n): ")) exporta(i);
}

/* Compara nomes para o qsort da lista de arquivos. */
static int compara_nomes(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

#define PASTA_EXEMPLOS "exemplos"
#define MAX_ARQS 99

/* Le os .json de exemplos/ em ordem alfabetica; devolve quantos (0 se a pasta nao existe). */
static int arquivos_exemplo(char arqs[][TAM_ENTRADA]) {
    DIR *d = opendir(PASTA_EXEMPLOS);
    struct dirent *e;
    int n = 0;
    if (!d) return 0;
    while ((e = readdir(d)) != NULL && n < MAX_ARQS) {
        size_t k = strlen(e->d_name);
        if (k > 5 && k < TAM_ENTRADA && strcmp(e->d_name + k - 5, ".json") == 0)
            snprintf(arqs[n++], TAM_ENTRADA, "%s", e->d_name);
    }
    closedir(d);
    qsort(arqs, (size_t)n, sizeof arqs[0], compara_nomes);
    return n;
}

/* Mostra os arquivos numerados em duas colunas (ordem de cima para baixo), ou em uma
 * se os nomes forem longos demais para 80 colunas. */
static void arquivos_imprime(char arqs[][TAM_ENTRADA], int n) {
    int w = 0, cols, linhas;
    for (int k = 0; k < n; k++)
        if (texto_largura(arqs[k]) > w) w = texto_largura(arqs[k]);
    cols = (2 * (6 + w) + 2 <= LARG_TELA - 1 && n > 6) ? 2 : 1;
    linhas = (n + cols - 1) / cols;
    for (int l = 0; l < linhas; l++) {
        for (int c = 0; c < cols; c++) {
            int k = c * linhas + l;
            if (k >= n) break;
            printf("  %2d  ", k + 1);
            if (c + 1 < cols && k + linhas < n) { texto_campo(arqs[k], w); fputs("  ", stdout); }
            else fputs(arqs[k], stdout);
        }
        putchar('\n');
    }
    printf("   0  outro arquivo (digitar o caminho)\n\n");
}

/* Opcao 1: escolhe um .json de exemplos/ pelo numero (ou digita o caminho) e adiciona
 * todos os automatos dele a lista. */
static void op_carregar(void) {
    static char arqs[MAX_ARQS][TAM_ENTRADA];
    static char nomes[MAX_LISTA][TAM_AUTO_NOME];
    static PalavrasTeste pt[MAX_LISTA];
    char buf[TAM_ENTRADA], arq[TAM_ENTRADA + 16];
    Automato *autos = carga;
    int n_arqs, n_lidos = 0, primeiro;
    long k;
    titulo("Carregar autômato");
    if (lista_cheia()) return;
    n_arqs = arquivos_exemplo(arqs);
    if (n_arqs > 0) {
        printf("Arquivos em %s/:\n", PASTA_EXEMPLOS);
        arquivos_imprime(arqs, n_arqs);
        if (!le_linha("Número ou caminho do arquivo .json: ", buf, sizeof buf) || !buf[0]) return;
        k = numero(buf);
        if (k == 0 && !le_linha("Caminho do arquivo .json: ", buf, sizeof buf)) return;
        if (k > n_arqs || (k < 0 && parece_numero(buf))) {
            printf("Número inválido: escolha de 0 a %d (ou digite o caminho).\n", n_arqs);
            return;
        }
        if (k > 0) snprintf(arq, sizeof arq, "%s/%s", PASTA_EXEMPLOS, arqs[k - 1]);
        else snprintf(arq, sizeof arq, "%s", buf);
    } else {
        if (!le_linha("Caminho do arquivo .json: ", buf, sizeof buf)) return;
        snprintf(arq, sizeof arq, "%s", buf);
    }
    if (!arq[0]) return;
    fflush(stdout);
    if (auto_le_arquivo(arq, autos, nomes, pt, MAX_LISTA - n_lista, &n_lidos) != 0) return;
    primeiro = n_lista;
    for (int j = 0; j < n_lidos; j++) {
        int i = adiciona(&autos[j], nomes[j]);
        testes[i] = pt[j];
    }
    if (n_lidos == 1) {
        mostra_automato(primeiro);
        return;
    }
    printf("\n%d autômatos carregados de %s:\n", n_lidos, arq);
    lista_imprime(primeiro, n_lista);
    puts("\nUse M para ver a tabela de um deles.");
}

/* Opcoes 2, 3, 4, 5 e 9: um automato de entrada, um de saida. `rotulo` gera a descricao
 * do resultado (ex.: "AFD de %s"). */
static void op_unaria(const char *tit, const char *nome, Unaria f, int so_afd, const char *rotulo) {
    static Automato r;                          /* static: ~280 KB fora da pilha */
    char de[TAM_ENTRADA], desc[TAM_DESC + 64];
    int i;
    titulo(tit);
    if (lista_cheia() || (i = escolhe_um(1)) < 0) return;
    if (so_afd && !exige_afd(i)) return;
    if (f == multi_ini_para_afnlambda && conj_conta(lista[i].ini) <= 1) {
        printf("[%d] já tem um único estado inicial (%s); nada a converter.\n", i,
               lista[i].nome[conj_primeiro(lista[i].ini)]);
        return;
    }
    fflush(stdout);
    if (f(&lista[i], &r) != 0) {
        printf("%s: operação não concluída.\n", nome);
        return;
    }
    snprintf(de, sizeof de, "%s([%d])", nome, i);
    snprintf(desc, sizeof desc, rotulo, nome_curto(i));
    resultado(&r, de, desc);
}

/* Opcoes 6, 7 e 8: dois AFDs, A e B. `rotulo` recebe os nomes curtos de A e de B. */
static void op_binaria(const char *tit, const char *nome, Binaria f, const char *rotulo) {
    static Automato r;                          /* static: ~280 KB fora da pilha */
    char de[TAM_ENTRADA], desc[2 * TAM_DESC + 64];
    int a, b;
    titulo(tit);
    if (lista_cheia() || lista_vazia()) return;
    if (n_lista < 2) {
        puts("Esta operação precisa de 2 autômatos (só há 1): carregue outro com a opção 1.");
        return;
    }
    lista_para_escolha();
    if ((a = pede_indice("Primeiro autômato (A): ")) < 0 || !exige_afd(a)) return;
    if ((b = pede_indice("Segundo autômato (B): ")) < 0 || !exige_afd(b)) return;
    fflush(stdout);
    if (f(&lista[a], &lista[b], &r) != 0) {
        printf("%s: operação não concluída.\n", nome);
        return;
    }
    snprintf(de, sizeof de, "%s([%d], [%d])", nome, a, b);
    snprintf(desc, sizeof desc, rotulo, nome_curto(a), nome_curto(b));
    resultado(&r, de, desc);
}

/* Linha que diz qual automato esta sendo testado. */
static void testando(int i) {
    fputs("\nTestando ", stdout);
    rotulo(i, 9);
    puts("\n");
}

/* Opcao T: testa palavras pelo terminal, por arquivo ou pelas palavras-teste do JSON. */
static void op_testar(void) {
    char buf[TAM_ENTRADA];
    int i;
    titulo("Testar palavras");
    if ((i = escolhe_um(0)) < 0) return;
    if (!le_linha("Testar como? t = digitar, a = arquivo .txt, p = palavras-teste (t/a/p): ", buf, sizeof buf))
        return;
    switch (le_opcao(buf)) {
    case 'T':
        testando(i);
        testa_terminal(&lista[i]);
        break;
    case 'A':
        if (!le_linha("Arquivo de palavras (.txt): ", buf, sizeof buf) || !buf[0]) return;
        testando(i);
        fflush(stdout);
        testa_arquivo(&lista[i], buf);
        break;
    case 'P':
        testando(i);
        testa_palavras_automato(&lista[i], &testes[i]);
        break;
    default:
        puts("Responda t, a ou p.");
    }
}

/* Opcao E: exporta um automato da lista. */
static void op_exportar(void) {
    int i;
    titulo("Exportar autômato");
    if ((i = escolhe_um(1)) >= 0) exporta(i);
}

/* Opcao M: mostra a tabela de um automato da lista. */
static void op_mostrar(void) {
    int i;
    titulo("Mostrar autômato");
    if ((i = escolhe_um(0)) >= 0) mostra_automato(i);
}

/* Opcao P: executa os testes automaticos das palavras cadastradas. */
static void op_palavras_teste(void) {
    int i;
    titulo("Palavras-teste");
    if ((i = escolhe_um(0)) < 0) return;
    testando(i);
    testa_palavras_automato(&lista[i], &testes[i]);
}

/* Opcao L: lista os automatos em memoria. */
static void op_listar(void) {
    titulo("Autômatos em memória");
    if (!lista_vazia()) lista_imprime(0, n_lista);
}

/* Desenha o menu: linha de estado (o que esta em memoria) e as opcoes em duas colunas.
 * As colunas sao alinhadas contando caracteres (os textos tem acentos e "λ"). */
static void menu_imprime(void) {
    static const char *opcoes[][2] = {
        { "1) Carregar autômato (.json)",   "6) União           (2 AFDs)" },
        { "2) Vários iniciais -> AFN-λ",    "7) Interseção      (2 AFDs)" },
        { "3) AFN-λ -> AFN",                "8) Subtração A-B   (2 AFDs)" },
        { "4) AFN -> AFD",                  "9) Complemento     (1 AFD)" },
        { "5) Minimizar AFD",               "T) Testar palavras" },
        { "M) Mostrar autômato",            "P) Palavras-teste do JSON" },
        { "E) Exportar (.json/.dot/.jff)",  "L) Listar autômatos" },
        { "0) Sair",                        "" },
    };
    puts("\n========================= LFA_AFs =========================");
    if (n_lista == 0) puts(" Em memória: nenhum autômato (use 1 para carregar)\n");
    else printf(" Em memória: %d autômato%s (L para listar)\n\n", n_lista, n_lista == 1 ? "" : "s");
    for (size_t k = 0; k < sizeof opcoes / sizeof opcoes[0]; k++) {
        putchar(' ');
        if (opcoes[k][1][0]) {
            texto_campo(opcoes[k][0], 34);
            puts(opcoes[k][1]);
        } else puts(opcoes[k][0]);
    }
}

/* Chama a funcao da opcao; os nomes passados sao os das funcoes que fazem o trabalho. */
static int executa(int op) {
    switch (op) {
    case '1': op_carregar(); break;
    case '2': op_unaria("Vários iniciais -> AFN-λ", "multi_ini_para_afnlambda", multi_ini_para_afnlambda, 0,
                        "AFN-λ de %s"); break;
    case '3': op_unaria("AFN-λ -> AFN", "afnlambda_para_afn", afnlambda_para_afn, 0, "AFN sem λ de %s"); break;
    case '4': op_unaria("AFN -> AFD", "afn_para_afd", afn_para_afd, 0, "AFD de %s"); break;
    case '5': op_unaria("Minimizar AFD", "afd_minimiza", afd_minimiza, 1, "AFD mínimo de %s"); break;
    case '6': op_binaria("União (A ∪ B)", "afd_uniao", afd_uniao, "União de %s e %s"); break;
    case '7': op_binaria("Interseção (A ∩ B)", "afd_intersecao", afd_intersecao, "Interseção de %s e %s"); break;
    case '8': op_binaria("Subtração (A - B)", "afd_subtracao", afd_subtracao, "Subtração %s - %s"); break;
    case '9': op_unaria("Complemento", "afd_complemento", afd_complemento, 1, "Complemento de %s"); break;
    case 'T': op_testar(); break;
    case 'E': op_exportar(); break;
    case 'M': op_mostrar(); break;
    case 'P': op_palavras_teste(); break;
    case 'L': op_listar(); break;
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
        if (!le_linha("\nOpção: ", linha, sizeof linha)) { putchar('\n'); break; }
        if ((op = le_opcao(linha)) == '0') break;
        if (!executa(op)) puts("Opção inválida: digite um dos códigos do menu (1-9, T, M, E, P, L ou 0).");
    }
}

/* Le e imprime os automatos do arquivo; retorna 0 se valido. */
static int mostra(const char *arq) {
    Automato *autos = carga;
    static char nomes[IO_MAX_AUTOS][TAM_AUTO_NOME];
    int n = 0;
    if (auto_le_arquivo(arq, autos, nomes, NULL, IO_MAX_AUTOS, &n) != 0) return 1;
    for (int i = 0; i < n; i++) {
        if (n > 1) printf("\n=== %s ===\n", nomes[i]);
        auto_imprime(&autos[i]);
    }
    return 0;
}

/* Sem argumentos abre o menu; --selftest e --mostra sao modos nao interativos usados nos testes e no CI. */
int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) { puts("selftest ok"); return 0; }
    if (argc > 2 && strcmp(argv[1], "--mostra") == 0) return mostra(argv[2]);
    if (argc > 1) {
        puts("uso: bin/lfa                     (menu)");
        puts("     bin/lfa --mostra <arquivo.json>  (imprime a tabela dos automatos)");
        return 1;
    }
    menu();
    return 0;
}
