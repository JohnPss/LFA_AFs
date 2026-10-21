/* io.c - leitura do arquivo .txt e impressao em tabela.
 *
 * Formato (detalhes no README e na issue #4):
 *     alfabeto: a b
 *     estados: q0 q1 q2
 *     iniciais: q0
 *     finais: q2
 *     transicoes:
 *     q0 a q0 q1        <- origem simbolo destino [destino ...]
 *     q0 & q2           <- '&' = lambda
 *
 * O arquivo e lido linha a linha. A variavel "etapa" diz o que esperamos:
 * 0 alfabeto, 1 estados, 2 iniciais, 3 finais, 4 transicoes, 5 linhas de transicao.
 * Cada funcao le_* devolve NULL se deu certo ou a mensagem de erro.
 */
#include <stdarg.h>
#include <string.h>
#include "io.h"

#define TAM_LINHA  4096                         /* cabe "estados:" com 64 nomes de 31 caracteres */
#define TAM_CELULA (MAX_EST * (TAM_NOME + 1) + 3)   /* "{q0,q1,...}" com todos os estados */
#define SEPARA     " \t"

static const char *CHAVES[] = {"alfabeto", "estados", "iniciais", "finais", "transicoes"};
static char msg[256];   /* mensagem de erro montada por erro() */

/* Monta a mensagem de erro como um printf e a devolve. */
static const char *erro(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof msg, fmt, args);
    va_end(args);
    return msg;
}

/* ---------- leitura ---------- */

/* Corta o comentario (#...) e o fim de linha (\n ou \r\n do Windows). */
static void limpa_linha(char *s) { s[strcspn(s, "#\r\n")] = '\0'; }

/* Remove espacos e tabs do inicio e do fim; devolve o novo inicio. */
static char *apara(char *s) {
    char *fim;
    while (*s == ' ' || *s == '\t') s++;
    fim = s + strlen(s);
    while (fim > s && (fim[-1] == ' ' || fim[-1] == '\t')) *--fim = '\0';
    return s;
}

/* Se a linha for "chave: resto", devolve resto; senao NULL. */
static char *tira_chave(char *linha, const char *chave) {
    char *dois_pontos = strchr(linha, ':');
    if (!dois_pontos) return NULL;
    *dois_pontos = '\0';
    return strcmp(apara(linha), chave) == 0 ? dois_pontos + 1 : NULL;
}

/* "alfabeto: a b c" - cada simbolo tem 1 caractere; '&' e reservado para lambda. */
static const char *le_alfabeto(Automato *a, char *resto) {
    for (char *t = strtok(resto, SEPARA); t; t = strtok(NULL, SEPARA)) {
        if (strlen(t) != 1 || t[0] == '&')
            return erro("simbolo invalido '%s' (use 1 caractere; '&' e reservado para lambda)", t);
        if (auto_indice_simbolo(a, t[0]) >= 0) return erro("simbolo repetido '%s'", t);
        if (auto_adiciona_simbolo(a, t[0]) < 0) return erro("mais de %d simbolos", MAX_SIM);
    }
    return NULL;
}

/* "estados: q0 q1" - nomes distintos com ate TAM_NOME-1 caracteres. */
static const char *le_estados(Automato *a, char *resto) {
    for (char *t = strtok(resto, SEPARA); t; t = strtok(NULL, SEPARA)) {
        if (strlen(t) >= TAM_NOME)
            return erro("nome de estado muito longo '%s' (maximo %d caracteres)", t, TAM_NOME - 1);
        if (auto_indice_estado(a, t) >= 0) return erro("estado repetido '%s'", t);
        if (auto_adiciona_estado(a, t) < 0) return erro("mais de %d estados", MAX_EST);
    }
    return a->n_est == 0 ? "nenhum estado declarado" : NULL;
}

/* Lista de nomes de estados ja declarados; liga o bit de cada um em *c (iniciais/finais). */
static const char *le_conjunto(Automato *a, char *resto, Conj *c) {
    for (char *t = strtok(resto, SEPARA); t; t = strtok(NULL, SEPARA)) {
        int q = auto_indice_estado(a, t);
        if (q < 0) return erro("estado nao declarado '%s'", t);
        *c |= CONJ_UNITARIO(q);
    }
    return NULL;
}

/* "origem simbolo destino [destino ...]"; simbolo '&' vai para a coluna LAMBDA. */
static const char *le_transicao(Automato *a, char *linha) {
    char *orig = strtok(linha, SEPARA);
    char *simb = strtok(NULL, SEPARA);
    char *t = strtok(NULL, SEPARA);
    int q, s;
    if (!t) return "transicao incompleta (use: origem simbolo destino [destino ...])";
    if ((q = auto_indice_estado(a, orig)) < 0) return erro("estado nao declarado '%s'", orig);
    if (strcmp(simb, "&") == 0)
        s = LAMBDA;
    else if (strlen(simb) != 1 || (s = auto_indice_simbolo(a, simb[0])) < 0)
        return erro("simbolo fora do alfabeto '%s'", simb);
    for (; t; t = strtok(NULL, SEPARA)) {
        int d = auto_indice_estado(a, t);
        if (d < 0) return erro("estado nao declarado '%s'", t);
        auto_adiciona_transicao(a, q, s, d);
    }
    return NULL;
}

/* Trata uma linha nao vazia de acordo com a etapa atual. */
static const char *processa_linha(Automato *a, char *linha, int *etapa) {
    const char *err;
    char *resto;
    if (*etapa == 5) return le_transicao(a, linha);
    if (!(resto = tira_chave(linha, CHAVES[*etapa])))
        return erro("esperado '%s:'", CHAVES[*etapa]);
    switch (*etapa) {
    case 0:  err = le_alfabeto(a, resto); break;
    case 1:  err = le_estados(a, resto); break;
    case 2:  err = le_conjunto(a, resto, &a->ini);
             if (!err && a->ini == CONJ_VAZIO) err = "nenhum estado inicial";
             break;
    case 3:  err = le_conjunto(a, resto, &a->fin); break;
    default: err = *apara(resto) ? "nada deve vir depois de 'transicoes:' na mesma linha" : NULL;
    }
    (*etapa)++;
    return err;
}

/* Le o arquivo para *a. Retorna 0 se ok; senao imprime "arquivo:linha: erro" e retorna 1. */
int auto_le(const char *arq, Automato *a) {
    char linha[TAM_LINHA];
    const char *err = NULL;
    int nlinha = 0, etapa = 0;
    FILE *f = fopen(arq, "r");
    if (!f) {
        fprintf(stderr, "%s: nao foi possivel abrir o arquivo\n", arq);
        return 1;
    }
    auto_zera(a);
    while (!err && fgets(linha, sizeof linha, f)) {
        char *s;
        nlinha++;
        if (!strchr(linha, '\n') && !feof(f)) { err = "linha muito longa"; break; }
        limpa_linha(linha);
        s = apara(linha);
        if (*s) err = processa_linha(a, s, &etapa);
    }
    fclose(f);
    if (err) fprintf(stderr, "%s:%d: %s\n", arq, nlinha, err);
    else if (etapa < 5) fprintf(stderr, "%s: faltou a linha '%s:'\n", arq, CHAVES[etapa]);
    return err || etapa < 5;
}

/* ---------- impressao ---------- */

/* Texto de um conjunto: "-" se vazio, "q1" se unitario, "{q0,q1}" se varios. */
static void conj_texto(const Automato *a, Conj c, char *buf) {
    int n = conj_conta(c), varios = n > 1;
    strcpy(buf, n == 0 ? "-" : varios ? "{" : "");
    for (int q = 0; q < a->n_est; q++)
        if (CONJ_TEM(c, q)) {
            strcat(buf, a->nome[q]);
            if (--n > 0) strcat(buf, ",");
        }
    if (varios) strcat(buf, "}");
}

/* A coluna s aparece na tabela? Simbolos sempre; lambda so se alguem usa. */
static int mostra_coluna(const Automato *a, int s) {
    if (s < a->n_sim) return 1;
    if (s != LAMBDA) return 0;
    for (int q = 0; q < a->n_est; q++)
        if (a->delta[q][LAMBDA]) return 1;
    return 0;
}

/* Largura comum das colunas: o maior texto entre nomes e celulas. */
static int largura(const Automato *a) {
    char cel[TAM_CELULA];
    int w = 1;
    for (int q = 0; q < a->n_est; q++) {
        if ((int)strlen(a->nome[q]) > w) w = (int)strlen(a->nome[q]);
        for (int s = 0; s <= LAMBDA; s++) {
            if (!mostra_coluna(a, s)) continue;
            conj_texto(a, a->delta[q][s], cel);
            if ((int)strlen(cel) > w) w = (int)strlen(cel);
        }
    }
    return w;
}

/* Uma linha da tabela: marcador (-> inicial, * final), nome e uma celula por coluna. */
static void imprime_linha(const Automato *a, int q, int w) {
    char cel[TAM_CELULA];
    int ini = (int)CONJ_TEM(a->ini, q), fin = (int)CONJ_TEM(a->fin, q);
    printf("%s %-*s", ini && fin ? "->*" : ini ? "-> " : fin ? "  *" : "   ", w, a->nome[q]);
    for (int s = 0; s <= LAMBDA; s++) {
        if (!mostra_coluna(a, s)) continue;
        conj_texto(a, a->delta[q][s], cel);
        printf(" | %-*s", w, cel);
    }
    printf("\n");
}

/* Imprime alfabeto, iniciais, finais e a tabela de transicao. */
void auto_imprime(const Automato *a) {
    char cel[TAM_CELULA];
    int w = largura(a);
    printf("Alfabeto:");
    for (int s = 0; s < a->n_sim; s++) printf(" %c", a->alfa[s]);
    conj_texto(a, a->ini, cel);
    printf("\nIniciais: %s\n", cel);
    conj_texto(a, a->fin, cel);
    printf("Finais:   %s\n\n%3s %-*s", cel, "", w, "");
    for (int s = 0; s <= LAMBDA; s++)
        if (mostra_coluna(a, s)) printf(" | %-*c", w, s == LAMBDA ? '&' : a->alfa[s]);
    printf("\n");
    for (int q = 0; q < a->n_est; q++) imprime_linha(a, q, w);
    printf("(-> inicial, * final, & lambda, - sem transicao)\n");
}
