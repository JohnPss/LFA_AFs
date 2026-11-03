/* equiv.c - verificador de equivalencia por forca bruta e CLI bin/equiv (issue #21, P3). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "equiv.h"
#include "simula.h"

#define MAX_AUTOS_ARQ 32
#define TAM_CAMINHO   512

typedef struct {
    const Automato *a, *b, *res;
    PredicadoEquiv pred;
    char alfa[EQUIV_MAX_ALFA];
    int n_sim;
    char *contra;
} ContextoEquiv;

/* Acrescenta ao vetor alfa os simbolos de 'a' que ainda nao estao presentes. */
static int adiciona_alfa(const Automato *a, char alfa[EQUIV_MAX_ALFA], int n) {
    if (!a) return n;
    for (int i = 0; i < a->n_sim; i++) {
        int ja_tem = 0;
        for (int j = 0; j < n; j++)
            if (alfa[j] == a->alfa[i]) { ja_tem = 1; break; }
        if (!ja_tem && n < EQUIV_MAX_ALFA) alfa[n++] = a->alfa[i];
    }
    return n;
}

/* Verifica se |Sigma|^tam_max ultrapassa o limite de 5 milhoes de palavras. */
static int excede_limite(int n_sim, int tam_max) {
    unsigned long long pot = 1ULL;
    if (n_sim <= 1) return 0;
    for (int i = 0; i < tam_max; i++) {
        pot *= (unsigned long long)n_sim;
        if (pot > EQUIV_MAX_PALAVRAS) {
            fprintf(stderr, "equiv: abortado (|Sigma|^N > %llu, |Sigma|=%d, N=%d)\n",
                    EQUIV_MAX_PALAVRAS, n_sim, tam_max);
            return 1;
        }
    }
    return 0;
}

/* Enumera recursivamente todas as palavras de comprimento exato 'tam' sobre ctx->alfa
 * e confere se aceita(res, w) coincide com pred(aceita(a, w), aceita(b, w)). */
static int busca_tam(const ContextoEquiv *ctx, char *w, int pos, int tam) {
    if (pos == tam) {
        int ra, rb, esp;
        w[tam] = '\0';
        ra = aceita(ctx->a, w);
        rb = ctx->b ? aceita(ctx->b, w) : 0;
        esp = ctx->pred(ra, rb) != 0;
        if (aceita(ctx->res, w) != esp) {
            if (ctx->contra) strcpy(ctx->contra, w);
            return 0;
        }
        return 1;
    }
    for (int s = 0; s < ctx->n_sim; s++) {
        w[pos] = ctx->alfa[s];
        if (!busca_tam(ctx, w, pos + 1, tam)) return 0;
    }
    return 1;
}

/* Verifica por forca bruta, em ordem crescente de tamanho (0..tam_max) sobre a uniao
 * dos alfabetos, se aceita(res, w) == pred(aceita(a, w), aceita(b, w)). */
int propriedade(const Automato *a, const Automato *b, const Automato *res,
                PredicadoEquiv pred, int tam_max, char *contraexemplo) {
    ContextoEquiv ctx;
    char w[TAM_PALAVRA];
    if (!a || !res || !pred || tam_max < 0 || tam_max >= TAM_PALAVRA) {
        fprintf(stderr, "equiv: parametros invalidos (tam_max=%d)\n", tam_max);
        return -1;
    }
    ctx.a = a; ctx.b = b; ctx.res = res; ctx.pred = pred;
    ctx.contra = contraexemplo;
    ctx.n_sim = adiciona_alfa(a, ctx.alfa, 0);
    ctx.n_sim = adiciona_alfa(b, ctx.alfa, ctx.n_sim);
    ctx.n_sim = adiciona_alfa(res, ctx.alfa, ctx.n_sim);
    if (excede_limite(ctx.n_sim, tam_max)) return -1;
    for (int tam = 0; tam <= tam_max; tam++)
        if (!busca_tam(&ctx, w, 0, tam)) return 0;
    return 1;
}

/* Predicados elementares para equivalencia, complemento, uniao, intersecao e subtracao. */
static int pred_id(int ra, int rb)    { (void)rb; return ra; }
static int pred_nao(int ra, int rb)   { (void)rb; return !ra; }
static int pred_ou(int ra, int rb)    { return ra || rb; }
static int pred_e(int ra, int rb)     { return ra && rb; }
static int pred_menos(int ra, int rb) { return ra && !rb; }

/* Compara dois automatos em todas as palavras de tamanho 0..tam_max. */
int equivalentes(const Automato *a, const Automato *b, int tam_max, char *contraexemplo) {
    return propriedade(a, NULL, b, pred_id, tam_max, contraexemplo);
}

/* Verifica se L(comp) = Sigma* - L(orig) em todas as palavras de tamanho 0..tam_max. */
int propriedade_complemento(const Automato *orig, const Automato *comp,
                            int tam_max, char *contraexemplo) {
    return propriedade(orig, NULL, comp, pred_nao, tam_max, contraexemplo);
}

/* Verifica se w pertence a U sse w pertence a A ou w pertence a B (0..tam_max). */
int propriedade_uniao(const Automato *a, const Automato *b, const Automato *u,
                      int tam_max, char *contraexemplo) {
    if (!a || !b || !u) return -1;
    return propriedade(a, b, u, pred_ou, tam_max, contraexemplo);
}

/* Verifica se w pertence a Inter sse w pertence a A e w pertence a B (0..tam_max). */
int propriedade_intersecao(const Automato *a, const Automato *b, const Automato *inter,
                           int tam_max, char *contraexemplo) {
    if (!a || !b || !inter) return -1;
    return propriedade(a, b, inter, pred_e, tam_max, contraexemplo);
}

/* Verifica se w pertence a Sub sse w pertence a A e w nao pertence a B (0..tam_max). */
int propriedade_subtracao(const Automato *a, const Automato *b, const Automato *sub,
                          int tam_max, char *contraexemplo) {
    if (!a || !b || !sub) return -1;
    return propriedade(a, b, sub, pred_menos, tam_max, contraexemplo);
}

/* Confere se o automato 'a' aceita todas as t->aceitas e rejeita todas as t->rejeitadas. */
int valida_palavras_teste(const Automato *a, const PalavrasTeste *t, char *contraexemplo) {
    if (!a) return -1;
    if (!t) return 1;
    for (int i = 0; i < t->n_aceitas; i++)
        if (!aceita(a, t->aceitas[i])) {
            if (contraexemplo) strcpy(contraexemplo, t->aceitas[i]);
            return 0;
        }
    for (int i = 0; i < t->n_rejeitadas; i++)
        if (aceita(a, t->rejeitadas[i])) {
            if (contraexemplo) strcpy(contraexemplo, t->rejeitadas[i]);
            return 0;
        }
    return 1;
}

/* Confronta 'a' e 'b' por forca bruta (0..tam_max) e cruza com as palavras-teste
 * declaradas nos JSONs (validando inclusive palavras maiores que tam_max). */
int equivalentes_com_testes(const Automato *a, const PalavrasTeste *ta,
                            const Automato *b, const PalavrasTeste *tb,
                            int tam_max, char *contraexemplo) {
    int r = equivalentes(a, b, tam_max, contraexemplo);
    if (r <= 0) return r;
    if (!valida_palavras_teste(a, ta, contraexemplo)) return 0;
    if (!valida_palavras_teste(b, tb, contraexemplo)) return 0;
    if (!valida_palavras_teste(b, ta, contraexemplo)) return 0;
    if (!valida_palavras_teste(a, tb, contraexemplo)) return 0;
    return 1;
}

#ifndef EQUIV_SEM_MAIN

/* Carrega um automato de um arquivo .txt ou .json (selecionando pelo nome se informado). */
static int carrega_spec(const char *arq, const char *nome_alvo,
                        Automato *out, PalavrasTeste *pt_out) {
    static Automato autos[MAX_AUTOS_ARQ];
    static char nomes[MAX_AUTOS_ARQ][TAM_AUTO_NOME];
    static PalavrasTeste pts[MAX_AUTOS_ARQ];
    int n = 0;
    if (auto_le_arquivo(arq, autos, nomes, pts, MAX_AUTOS_ARQ, &n) != 0) return 1;
    if (!nome_alvo || !nome_alvo[0]) {
        *out = autos[0];
        *pt_out = pts[0];
        return 0;
    }
    for (int i = 0; i < n; i++)
        if (strcmp(nomes[i], nome_alvo) == 0) {
            *out = autos[i];
            *pt_out = pts[i];
            return 0;
        }
    fprintf(stderr, "%s: automato \"%s\" nao encontrado\n", arq, nome_alvo);
    return 1;
}

/* Interpreta um argumento "arquivo" ou "arquivo.json:nome_automato". */
static int carrega_arg(const char *spec, Automato *out, PalavrasTeste *pt_out) {
    char arq[TAM_CAMINHO];
    const char *sep = strchr(spec, ':');
    size_t len;
    if (!sep) return carrega_spec(spec, NULL, out, pt_out);
    len = (size_t)(sep - spec);
    if (len == 0 || len >= sizeof arq || sep[1] == '\0') {
        fprintf(stderr, "equiv: especificacao invalida: %s\n", spec);
        return 1;
    }
    memcpy(arq, spec, len);
    arq[len] = '\0';
    return carrega_spec(arq, sep + 1, out, pt_out);
}

/* Converte string para tam_max (0..TAM_PALAVRA-1); retorna 1 se valido, 0 caso contrario. */
static int le_tam_max(const char *s, int *tam_max) {
    char *fim;
    long v;
    if (!s || !s[0]) return 0;
    v = strtol(s, &fim, 10);
    if (*fim != '\0' || v < 0 || v >= TAM_PALAVRA) return 0;
    *tam_max = (int)v;
    return 1;
}

/* Verifica se a string termina com o sufixo informado. */
static int termina_com(const char *s, const char *sufixo) {
    size_t ls, lx;
    if (!s || !sufixo) return 0;
    ls = strlen(s);
    lx = strlen(sufixo);
    return ls >= lx && strcmp(s + ls - lx, sufixo) == 0;
}

/* Processa os argumentos da linha de comando e carrega os dois automatos A e B. */
static int processa_cli(int argc, char **argv, Automato *a, PalavrasTeste *ta,
                        Automato *b, PalavrasTeste *tb, int *tam_max) {
    *tam_max = EQUIV_TAM_PADRAO;
    if (argc == 3)
        return carrega_arg(argv[1], a, ta) == 0 && carrega_arg(argv[2], b, tb) == 0;
    if (argc == 4 && termina_com(argv[1], ".json") && !strchr(argv[1], ':') &&
        !strchr(argv[2], '.') && !strchr(argv[2], '/') && !strchr(argv[2], ':'))
        return carrega_spec(argv[1], argv[2], a, ta) == 0 &&
               carrega_spec(argv[1], argv[3], b, tb) == 0;
    if (argc == 4 && le_tam_max(argv[3], tam_max))
        return carrega_arg(argv[1], a, ta) == 0 && carrega_arg(argv[2], b, tb) == 0;
    if (argc == 5 && le_tam_max(argv[4], tam_max))
        return carrega_spec(argv[1], argv[2], a, ta) == 0 &&
               carrega_spec(argv[1], argv[3], b, tb) == 0;
    fprintf(stderr, "uso: bin/equiv <a.txt|a.json[:nome]> <b.txt|b.json[:nome]> [N]\n"
                    "     bin/equiv <arquivo.json> <automato1> <automato2> [N]\n");
    return 0;
}

/* Identifica o resultado esperado no JSON para a palavra-teste inconsistente. */
static const char *esperado_no_json(const PalavrasTeste *ta, const PalavrasTeste *tb,
                                    const char *w, int ra) {
    if (ta) {
        for (int i = 0; i < ta->n_aceitas; i++)
            if (strcmp(ta->aceitas[i], w) == 0) return "ACEITA";
        for (int i = 0; i < ta->n_rejeitadas; i++)
            if (strcmp(ta->rejeitadas[i], w) == 0) return "REJEITA";
    }
    if (tb) {
        for (int i = 0; i < tb->n_aceitas; i++)
            if (strcmp(tb->aceitas[i], w) == 0) return "ACEITA";
        for (int i = 0; i < tb->n_rejeitadas; i++)
            if (strcmp(tb->rejeitadas[i], w) == 0) return "REJEITA";
    }
    return ra ? "REJEITA" : "ACEITA";
}

/* Ponto de entrada do utilitario bin/equiv: compara dois automatos e imprime contraexemplo. */
int main(int argc, char **argv) {
    static Automato a, b;
    static PalavrasTeste ta, tb;
    char contra[TAM_PALAVRA] = "";
    int tam_max, r;
    if (!processa_cli(argc, argv, &a, &ta, &b, &tb, &tam_max)) return 2;
    r = equivalentes_com_testes(&a, &ta, &b, &tb, tam_max, contra);
    if (r < 0) return 2;
    if (r == 0) {
        int ra = aceita(&a, contra);
        int rb = aceita(&b, contra);
        if (ra == rb) {
            printf("PALAVRA-TESTE INCONSISTENTE: \"%s\" (A=%s, B=%s, esperado no JSON=%s)\n",
                   contra,
                   ra ? "ACEITA" : "REJEITA",
                   rb ? "ACEITA" : "REJEITA",
                   esperado_no_json(&ta, &tb, contra, ra));
            return 3;
        }
        printf("DIFERENTES: contraexemplo \"%s\" (A=%s, B=%s)\n", contra,
               ra ? "ACEITA" : "REJEITA",
               rb ? "ACEITA" : "REJEITA");
        return 1;
    }
    printf("EQUIVALENTES (tamanho 0..%d)\n", tam_max);
    return 0;
}

#endif
