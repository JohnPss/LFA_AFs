/* io.c - leitura de arquivos (.json e .txt) e impressao em tabela.
 *
 * Formato JSON do professor (multiplos automatos por arquivo):
 * {
 *   "automato1": {
 *     "alfabeto": ["a","b"],
 *     "estados": ["Q0","Q1","Q2"],
 *     "estados-finais": ["Q2"],
 *     "estados-iniciais": ["Q0"],
 *     "transicoes": [["Q0","Q0","a"],["Q0","Q0","b"],["Q1","Q2","&"]],
 *     "palavras-teste": {"aceitas": ["abab","ab"], "rejeitadas": ["abb","bbb"]}
 *   }
 * }
 * Regras: transicao = [origem, destino, simbolo]; '&' = lambda;
 * conjuntos aceitam [] e {}; chaves em qualquer ordem; palavras-teste opcional.
 * Formato legado .txt preservado para retrocompatibilidade.
 */
#include <stdarg.h>
#include <string.h>
#include "io.h"

#define TAM_LINHA      4096
#define TAM_CELULA     (MAX_EST * (TAM_NOME + 1) + 3)
#define TAM_TOKEN      512
#define MAX_JSON_TRANS 8192
#define SEPARA         " \t"

static const char *CHAVES[] = {"alfabeto", "estados", "iniciais", "finais", "transicoes"};
static char msg[256];
static int ultimo_erro_linha = 0;

/* Monta mensagem de erro formatada. */
static const char *erro(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof msg, fmt, args);
    va_end(args);
    ultimo_erro_linha = 0;
    return msg;
}

/* Monta erro associado a uma linha especifica do arquivo. */
static const char *erro_linha(int linha, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof msg, fmt, args);
    va_end(args);
    ultimo_erro_linha = linha;
    return msg;
}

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

/* ---------- parser .txt (legado) ---------- */

/* "alfabeto: a b c" - cada simbolo tem 1 caractere; '&' e reservado para lambda. */
static const char *le_alfabeto_txt(Automato *a, char *resto) {
    for (char *t = strtok(resto, SEPARA); t; t = strtok(NULL, SEPARA)) {
        if (strlen(t) != 1 || t[0] == '&')
            return erro("simbolo invalido '%s' (use 1 caractere; '&' e reservado para lambda)", t);
        if (auto_indice_simbolo(a, t[0]) >= 0) return erro("simbolo repetido '%s'", t);
        if (auto_adiciona_simbolo(a, t[0]) < 0) return erro("mais de %d simbolos", MAX_SIM);
    }
    return NULL;
}

/* "estados: q0 q1" - nomes distintos com ate TAM_NOME-1 caracteres. */
static const char *le_estados_txt(Automato *a, char *resto) {
    for (char *t = strtok(resto, SEPARA); t; t = strtok(NULL, SEPARA)) {
        if (strlen(t) >= TAM_NOME)
            return erro("nome de estado muito longo '%s' (maximo %d caracteres)", t, TAM_NOME - 1);
        if (auto_indice_estado(a, t) >= 0) return erro("estado repetido '%s'", t);
        if (auto_adiciona_estado(a, t) < 0) return erro("mais de %d estados", MAX_EST);
    }
    return a->n_est == 0 ? "nenhum estado declarado" : NULL;
}

/* Lista de nomes de estados ja declarados; liga o bit de cada um em *c. */
static const char *le_conjunto_txt(Automato *a, char *resto, Conj *c) {
    for (char *t = strtok(resto, SEPARA); t; t = strtok(NULL, SEPARA)) {
        int q = auto_indice_estado(a, t);
        if (q < 0) return erro("estado nao declarado '%s'", t);
        *c |= CONJ_UNITARIO(q);
    }
    return NULL;
}

/* "origem simbolo destino [destino ...]"; simbolo '&' vai para a coluna LAMBDA. */
static const char *le_transicao_txt(Automato *a, char *linha) {
    char *orig = strtok(linha, SEPARA);
    char *simb = strtok(NULL, SEPARA);
    char *t = strtok(NULL, SEPARA);
    int q, s;
    if (!t) return "transicao incompleta (use: origem simbolo destino [destino ...])";
    if ((q = auto_indice_estado(a, orig)) < 0) return erro("estado nao declarado '%s'", orig);
    if (strcmp(simb, "&") == 0) s = LAMBDA;
    else if (strlen(simb) != 1 || (s = auto_indice_simbolo(a, simb[0])) < 0)
        return erro("simbolo fora do alfabeto '%s'", simb);
    for (; t; t = strtok(NULL, SEPARA)) {
        int d = auto_indice_estado(a, t);
        if (d < 0) return erro("estado nao declarado '%s'", t);
        auto_adiciona_transicao(a, q, s, d);
    }
    return NULL;
}

/* Trata uma linha nao vazia do .txt de acordo com a etapa atual. */
static const char *processa_linha_txt(Automato *a, char *linha, int *etapa) {
    const char *err;
    char *resto;
    if (*etapa == 5) return le_transicao_txt(a, linha);
    if (!(resto = tira_chave(linha, CHAVES[*etapa])))
        return erro("esperado '%s:'", CHAVES[*etapa]);
    switch (*etapa) {
    case 0:  err = le_alfabeto_txt(a, resto); break;
    case 1:  err = le_estados_txt(a, resto); break;
    case 2:  err = le_conjunto_txt(a, resto, &a->ini);
             if (!err && a->ini == CONJ_VAZIO) err = "nenhum estado inicial";
             break;
    case 3:  err = le_conjunto_txt(a, resto, &a->fin); break;
    default: err = *apara(resto) ? "nada deve vir depois de 'transicoes:' na mesma linha" : NULL;
    }
    (*etapa)++;
    return err;
}

/* Leitura legada linha a linha para formato .txt. */
static int auto_le_txt(const char *arq, Automato *a) {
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
        if (*s) err = processa_linha_txt(a, s, &etapa);
    }
    fclose(f);
    if (err) fprintf(stderr, "%s:%d: %s\n", arq, nlinha, err);
    else if (etapa < 5) fprintf(stderr, "%s: faltou a linha '%s:'\n", arq, CHAVES[etapa]);
    return err || etapa < 5;
}

/* ---------- parser JSON ---------- */

typedef enum {
    TOK_FIM = 0,
    TOK_STRING = 256,
    TOK_ERRO = 257
} TokTipo;

typedef struct {
    const char *src;
    int pos;
    int linha;
    int tok;
    int tok_linha;
    char texto[TAM_TOKEN];
} JsonLex;

typedef struct {
    char orig[TAM_NOME];
    char dest[TAM_NOME];
    char simb[TAM_NOME];
    int linha;
} TransicaoJson;

/* Pula espacos em branco e comentarios de linha (# ou //). */
static void json_pula_espacos(JsonLex *lex) {
    while (lex->src[lex->pos]) {
        char c = lex->src[lex->pos];
        if (c == ' ' || c == '\t' || c == '\r') lex->pos++;
        else if (c == '\n') { lex->linha++; lex->pos++; }
        else if (c == '#' || (c == '/' && lex->src[lex->pos + 1] == '/')) {
            while (lex->src[lex->pos] && lex->src[lex->pos] != '\n') lex->pos++;
        } else break;
    }
}

/* Le uma cadeia entre aspas com suporte a sequencias de escape basicas. */
static int json_le_string(JsonLex *lex) {
    int i = 0;
    lex->pos++;
    while (lex->src[lex->pos] && lex->src[lex->pos] != '"') {
        char c = lex->src[lex->pos];
        if (c == '\n') return TOK_ERRO;
        if (c == '\\') {
            lex->pos++;
            c = lex->src[lex->pos];
            if (!c) return TOK_ERRO;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
            else if (c == 'r') c = '\r';
        }
        if (i < (int)sizeof(lex->texto) - 1) lex->texto[i++] = c;
        lex->pos++;
    }
    if (lex->src[lex->pos] != '"') return TOK_ERRO;
    lex->pos++;
    lex->texto[i] = '\0';
    return TOK_STRING;
}

/* Extrai o proximo token do lexico JSON. */
static void json_lex_avanca(JsonLex *lex) {
    json_pula_espacos(lex);
    lex->tok_linha = lex->linha;
    char c = lex->src[lex->pos];
    if (c == '\0') { lex->tok = TOK_FIM; return; }
    if (c == '{' || c == '}' || c == '[' || c == ']' || c == ':' || c == ',') {
        lex->pos++;
        lex->tok = (unsigned char)c;
        return;
    }
    if (c == '"') { lex->tok = json_le_string(lex); return; }
    lex->tok = TOK_ERRO;
    lex->pos++;
}

/* Inicializa o lexico e le o primeiro token. */
static void json_lex_init(JsonLex *lex, const char *src) {
    lex->src = src;
    lex->pos = 0;
    lex->linha = 1;
    lex->tok_linha = 1;
    lex->texto[0] = '\0';
    json_lex_avanca(lex);
}

/* Le lista ou conjunto de strings delimitado por [] ou {}. */
static const char *le_conjunto_json(JsonLex *lex, char lista[][TAM_NOME], int max, int *n) {
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{'");
    *n = 0;
    json_lex_avanca(lex);
    if (lex->tok == fecha) { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperado elemento em string");
        if (*n >= max) return erro_linha(lex->tok_linha, "limite de elementos excedido");
        if (strlen(lex->texto) >= TAM_NOME)
            return erro_linha(lex->tok_linha, "nome de estado muito longo '%s' (maximo %d caracteres)",
                              lex->texto, TAM_NOME - 1);
        strcpy(lista[(*n)++], lex->texto);
        json_lex_avanca(lex);
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        } else if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        else return erro_linha(lex->tok_linha, "esperado ',' ou fechamento do conjunto");
    }
    return NULL;
}

/* Le lista de palavras-teste (strings de ate TAM_PALAVRA). */
static const char *le_lista_palavras(JsonLex *lex, char lista[][TAM_PALAVRA], int max, int *n) {
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{'");
    *n = 0;
    json_lex_avanca(lex);
    if (lex->tok == fecha) { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada palavra de teste");
        if (lista && *n < max && strlen(lex->texto) < TAM_PALAVRA) {
            strcpy(lista[(*n)++], lex->texto);
        } else if (!lista) {
            (*n)++;
        }
        json_lex_avanca(lex);
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        } else if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        else return erro_linha(lex->tok_linha, "esperado ',' ou fechamento de lista de palavras");
    }
    return NULL;
}

/* Le uma transicao individual no formato [origem, destino, simbolo]. */
static const char *le_uma_transicao(JsonLex *lex, TransicaoJson *t) {
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{' para transicao");
    t->linha = lex->tok_linha;
    json_lex_avanca(lex);

    if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada origem da transicao");
    strncpy(t->orig, lex->texto, TAM_NOME - 1);
    t->orig[TAM_NOME - 1] = '\0';
    json_lex_avanca(lex);
    if (lex->tok != ',') return erro_linha(lex->tok_linha, "esperada virgula apos origem");
    json_lex_avanca(lex);

    if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperado destino da transicao");
    strncpy(t->dest, lex->texto, TAM_NOME - 1);
    t->dest[TAM_NOME - 1] = '\0';
    json_lex_avanca(lex);
    if (lex->tok != ',') return erro_linha(lex->tok_linha, "esperada virgula apos destino");
    json_lex_avanca(lex);

    if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperado simbolo da transicao");
    strncpy(t->simb, lex->texto, TAM_NOME - 1);
    t->simb[TAM_NOME - 1] = '\0';
    json_lex_avanca(lex);

    if (lex->tok != fecha)
        return erro_linha(lex->tok_linha, "transicao deve ter exatamente 3 elementos [origem, destino, simbolo]");
    json_lex_avanca(lex);
    return NULL;
}

/* Le conjunto de transicoes contendo triplas [origem, destino, simbolo]. */
static const char *le_transicoes_json(JsonLex *lex, TransicaoJson *trans, int max, int *n) {
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{' em transicoes");
    *n = 0;
    json_lex_avanca(lex);
    if (lex->tok == fecha) { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (*n >= max) return erro_linha(lex->tok_linha, "limite de transicoes atingido");
        const char *err = le_uma_transicao(lex, &trans[*n]);
        if (err) return err;
        (*n)++;
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        } else if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        else return erro_linha(lex->tok_linha, "esperado ',' ou fechamento de transicoes");
    }
    return NULL;
}

/* Le o objeto opcional palavras-teste ("aceitas" e "rejeitadas"). */
static const char *le_palavras_teste(JsonLex *lex, PalavrasTeste *pt) {
    if (lex->tok != '{') return erro_linha(lex->tok_linha, "esperado '{' em palavras-teste");
    json_lex_avanca(lex);
    if (pt) { pt->n_aceitas = 0; pt->n_rejeitadas = 0; }
    if (lex->tok == '}') { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada chave em palavras-teste");
        char chave[64];
        strncpy(chave, lex->texto, sizeof chave - 1);
        chave[sizeof chave - 1] = '\0';
        json_lex_avanca(lex);
        if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' apos chave");
        json_lex_avanca(lex);

        const char *err = NULL;
        if (strcmp(chave, "aceitas") == 0) {
            err = le_lista_palavras(lex, pt ? pt->aceitas : NULL, MAX_PALAVRAS, pt ? &pt->n_aceitas : &(int){0});
        } else if (strcmp(chave, "rejeitadas") == 0) {
            err = le_lista_palavras(lex, pt ? pt->rejeitadas : NULL, MAX_PALAVRAS, pt ? &pt->n_rejeitadas : &(int){0});
        } else return erro_linha(lex->tok_linha, "chave desconhecida '%s' em palavras-teste", chave);
        if (err) return err;

        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == '}') { json_lex_avanca(lex); break; }
        } else if (lex->tok == '}') { json_lex_avanca(lex); break; }
        else return erro_linha(lex->tok_linha, "esperado ',' ou '}' em palavras-teste");
    }
    return NULL;
}

/* Valida simbolos do alfabeto e adiciona ao automato. */
static const char *valida_alfabeto(Automato *a, char alfa[][TAM_NOME], int n, int linha) {
    if (n > MAX_SIM) return erro_linha(linha, "mais de %d simbolos", MAX_SIM);
    for (int i = 0; i < n; i++) {
        if (strlen(alfa[i]) != 1 || alfa[i][0] == '&')
            return erro_linha(linha, "simbolo invalido '%s' (use 1 caractere; '&' e reservado para lambda)", alfa[i]);
        if (auto_indice_simbolo(a, alfa[i][0]) >= 0)
            return erro_linha(linha, "simbolo repetido '%s'", alfa[i]);
        auto_adiciona_simbolo(a, alfa[i][0]);
    }
    return NULL;
}

/* Valida e cadastra nomes de estados no automato. */
static const char *valida_estados(Automato *a, char est[][TAM_NOME], int n, int linha) {
    if (n == 0) return erro_linha(linha, "nenhum estado declarado");
    if (n > MAX_EST) return erro_linha(linha, "mais de %d estados", MAX_EST);
    for (int i = 0; i < n; i++) {
        if (strlen(est[i]) == 0) return erro_linha(linha, "nome de estado vazio");
        if (auto_indice_estado(a, est[i]) >= 0) return erro_linha(linha, "estado repetido '%s'", est[i]);
        auto_adiciona_estado(a, est[i]);
    }
    return NULL;
}

/* Valida e cadastra conjuntos de estados iniciais e finais. */
static const char *valida_iniciais_finais(Automato *a, char ini[][TAM_NOME], int n_ini, int l_ini,
                                         char fin[][TAM_NOME], int n_fin, int l_fin) {
    if (n_ini == 0) return erro_linha(l_ini, "nenhum estado inicial");
    for (int i = 0; i < n_ini; i++) {
        int q = auto_indice_estado(a, ini[i]);
        if (q < 0) return erro_linha(l_ini, "estado nao declarado '%s'", ini[i]);
        a->ini |= CONJ_UNITARIO(q);
    }
    for (int i = 0; i < n_fin; i++) {
        int q = auto_indice_estado(a, fin[i]);
        if (q < 0) return erro_linha(l_fin, "estado nao declarado '%s'", fin[i]);
        a->fin |= CONJ_UNITARIO(q);
    }
    return NULL;
}

/* Valida e cadastra transicoes coletadas no JSON. */
static const char *valida_transicoes(Automato *a, const TransicaoJson *trans, int n) {
    for (int i = 0; i < n; i++) {
        int q = auto_indice_estado(a, trans[i].orig);
        if (q < 0) return erro_linha(trans[i].linha, "estado nao declarado '%s'", trans[i].orig);
        int d = auto_indice_estado(a, trans[i].dest);
        if (d < 0) return erro_linha(trans[i].linha, "estado nao declarado '%s'", trans[i].dest);
        int s;
        if (strcmp(trans[i].simb, "&") == 0) s = LAMBDA;
        else if (strlen(trans[i].simb) != 1 || (s = auto_indice_simbolo(a, trans[i].simb[0])) < 0)
            return erro_linha(trans[i].linha, "simbolo fora do alfabeto '%s'", trans[i].simb);
        auto_adiciona_transicao(a, q, s, d);
    }
    return NULL;
}

/* Estrutura intermediaria para coletar dados do automato durante o parsing. */
typedef struct {
    char alfa[MAX_SIM + 2][TAM_NOME];
    char est[MAX_EST + 2][TAM_NOME];
    char ini[MAX_EST + 2][TAM_NOME];
    char fin[MAX_EST + 2][TAM_NOME];
    TransicaoJson trans[MAX_JSON_TRANS];
    int n_alfa, n_est, n_ini, n_fin, n_trans;
    int tem_alfa, tem_est, tem_ini, tem_fin, tem_trans;
    int l_alfa, l_est, l_ini, l_fin;
} AutomatoTemp;

/* Trata uma chave e seu respectivo valor dentro do objeto de um automato. */
static const char *trata_campo_json(JsonLex *lex, AutomatoTemp *t, PalavrasTeste *pt) {
    char chave[64];
    int lch = lex->tok_linha;
    strncpy(chave, lex->texto, sizeof chave - 1);
    chave[sizeof chave - 1] = '\0';
    json_lex_avanca(lex);
    if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' apos chave");
    json_lex_avanca(lex);

    if (strcmp(chave, "alfabeto") == 0) {
        if (t->tem_alfa) return erro_linha(lch, "chave repetida 'alfabeto'");
        t->tem_alfa = 1; t->l_alfa = lch;
        return le_conjunto_json(lex, t->alfa, MAX_SIM + 1, &t->n_alfa);
    } else if (strcmp(chave, "estados") == 0) {
        if (t->tem_est) return erro_linha(lch, "chave repetida 'estados'");
        t->tem_est = 1; t->l_est = lch;
        return le_conjunto_json(lex, t->est, MAX_EST + 1, &t->n_est);
    } else if (strcmp(chave, "estados-iniciais") == 0) {
        if (t->tem_ini) return erro_linha(lch, "chave repetida 'estados-iniciais'");
        t->tem_ini = 1; t->l_ini = lch;
        return le_conjunto_json(lex, t->ini, MAX_EST + 1, &t->n_ini);
    } else if (strcmp(chave, "estados-finais") == 0) {
        if (t->tem_fin) return erro_linha(lch, "chave repetida 'estados-finais'");
        t->tem_fin = 1; t->l_fin = lch;
        return le_conjunto_json(lex, t->fin, MAX_EST + 1, &t->n_fin);
    } else if (strcmp(chave, "transicoes") == 0) {
        if (t->tem_trans) return erro_linha(lch, "chave repetida 'transicoes'");
        t->tem_trans = 1;
        return le_transicoes_json(lex, t->trans, MAX_JSON_TRANS, &t->n_trans);
    } else if (strcmp(chave, "palavras-teste") == 0) {
        return le_palavras_teste(lex, pt);
    }
    return erro_linha(lch, "chave desconhecida '%s' no automato", chave);
}

/* Le as chaves de um automato em qualquer ordem e preenche a struct final. */
static const char *le_automato_json(JsonLex *lex, Automato *a, PalavrasTeste *pt) {
    static AutomatoTemp t;
    PalavrasTeste pt_local;
    memset(&t, 0, sizeof t);
    memset(&pt_local, 0, sizeof pt_local);
    if (lex->tok != '{') return erro_linha(lex->tok_linha, "esperado '{' no inicio do automato");
    json_lex_avanca(lex);
    while (lex->tok != '}') {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada chave do automato");
        const char *err = trata_campo_json(lex, &t, &pt_local);
        if (err) return err;
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == '}') break;
        } else if (lex->tok != '}') return erro_linha(lex->tok_linha, "esperado ',' ou '}'");
    }
    json_lex_avanca(lex);
    if (pt) *pt = pt_local;

    if (!t.tem_alfa) return erro_linha(lex->tok_linha, "faltou a chave 'alfabeto'");
    if (!t.tem_est) return erro_linha(lex->tok_linha, "faltou a chave 'estados'");
    if (!t.tem_ini) return erro_linha(lex->tok_linha, "faltou a chave 'estados-iniciais'");
    if (!t.tem_fin) return erro_linha(lex->tok_linha, "faltou a chave 'estados-finais'");
    if (!t.tem_trans) return erro_linha(lex->tok_linha, "faltou a chave 'transicoes'");

    auto_zera(a);
    const char *err;
    if ((err = valida_alfabeto(a, t.alfa, t.n_alfa, t.l_alfa))) return err;
    if ((err = valida_estados(a, t.est, t.n_est, t.l_est))) return err;
    if ((err = valida_iniciais_finais(a, t.ini, t.n_ini, t.l_ini, t.fin, t.n_fin, t.l_fin))) return err;
    return valida_transicoes(a, t.trans, t.n_trans);
}

/* Processa o objeto raiz do JSON carregando todos os automatos declarados. */
static const char *processa_raiz_json(JsonLex *lex, Automato *lista, char nomes[][TAM_AUTO_NOME],
                                      PalavrasTeste *testes, int max, int *n) {
    if (lex->tok != '{') return erro_linha(lex->tok_linha, "JSON deve comecar com '{'");
    json_lex_avanca(lex);
    *n = 0;
    while (lex->tok != '}' && lex->tok != TOK_FIM) {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperado nome do automato");
        char nome[TAM_AUTO_NOME];
        strncpy(nome, lex->texto, sizeof nome - 1);
        nome[sizeof nome - 1] = '\0';
        json_lex_avanca(lex);
        if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' apos nome do automato");
        json_lex_avanca(lex);

        if (*n >= max) return erro_linha(lex->tok_linha, "limite de automatos no arquivo excedido");
        Automato *a = &lista[*n];
        PalavrasTeste *pt = testes ? &testes[*n] : NULL;
        const char *err = le_automato_json(lex, a, pt);
        if (err) return err;
        if (nomes) {
            strncpy(nomes[*n], nome, TAM_AUTO_NOME - 1);
            nomes[*n][TAM_AUTO_NOME - 1] = '\0';
        }
        (*n)++;
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == '}') break;
        } else if (lex->tok != '}') return erro_linha(lex->tok_linha, "esperado ',' ou '}'");
    }
    if (lex->tok != '}') return erro_linha(lex->tok_linha, "JSON nao finalizado com '}'");
    json_lex_avanca(lex);
    if (lex->tok != TOK_FIM) return erro_linha(lex->tok_linha, "conteudo inesperado apos fim do JSON");
    if (*n == 0) return erro_linha(lex->tok_linha, "nenhum automato encontrado no arquivo");
    return NULL;
}

/* Leitura de arquivo .json preenchendo lista de automatos e palavras-teste. */
static int auto_le_json(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                        PalavrasTeste *testes, int max, int *n) {
    static char buf[2 * 1024 * 1024];
    FILE *f = fopen(arq, "rb");
    if (!f) {
        fprintf(stderr, "%s: nao foi possivel abrir o arquivo\n", arq);
        return 1;
    }
    size_t lidos = fread(buf, 1, sizeof(buf) - 1, f);
    if (!feof(f)) {
        fclose(f);
        fprintf(stderr, "%s: arquivo muito grande\n", arq);
        return 1;
    }
    buf[lidos] = '\0';
    fclose(f);

    if (lidos == 0) {
        fprintf(stderr, "%s: arquivo vazio\n", arq);
        return 1;
    }

    JsonLex lex;
    json_lex_init(&lex, buf);
    const char *err = processa_raiz_json(&lex, lista, nomes, testes, max, n);
    if (err) {
        int l = ultimo_erro_linha ? ultimo_erro_linha : lex.tok_linha;
        if (l > 0) fprintf(stderr, "%s:%d: %s\n", arq, l, err);
        else fprintf(stderr, "%s: %s\n", arq, err);
        return 1;
    }
    return 0;
}

/* ---------- funcoes publicas de leitura ---------- */

/* Le automato unico de arquivo .txt ou primeiro automato de .json. */
int auto_le(const char *arq, Automato *a) {
    const char *ext = strrchr(arq, '.');
    if (ext && strcmp(ext, ".json") == 0) {
        int n = 0;
        char nomes[1][TAM_AUTO_NOME];
        return auto_le_json(arq, a, nomes, NULL, 1, &n);
    }
    return auto_le_txt(arq, a);
}

/* Le varios automatos do arquivo (.json com varios ou .txt com um). */
int auto_le_arquivo(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                    PalavrasTeste *testes, int max, int *n) {
    const char *ext = strrchr(arq, '.');
    if (ext && strcmp(ext, ".json") == 0) {
        return auto_le_json(arq, lista, nomes, testes, max, n);
    }
    if (max < 1) return 1;
    int r = auto_le_txt(arq, &lista[0]);
    if (r == 0) {
        *n = 1;
        if (nomes) {
            strncpy(nomes[0], arq, TAM_AUTO_NOME - 1);
            nomes[0][TAM_AUTO_NOME - 1] = '\0';
        }
        if (testes) {
            testes[0].n_aceitas = 0;
            testes[0].n_rejeitadas = 0;
        }
    }
    return r;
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
