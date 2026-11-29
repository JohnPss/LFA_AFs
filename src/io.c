/* io.c - leitura de arquivos .json e impressao em tabela.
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
 * Regras: transicao = [origem, destino, simbolo]; '&', "λ" ou "ε" = lambda;
 * conjuntos aceitam [] e {}; chaves em qualquer ordem; palavras-teste opcional.
 * Variacoes aceitas: "descricao" (texto livre), "estado-inicial": "Q0" no lugar de
 * "estados-iniciais" (os dois juntos e erro) e "palavras-teste" na raiz, fora do automato,
 * como no quadro: nesse caso vale para o automato imediatamente anterior no arquivo.
 * Automatos so sao lidos de .json (o .txt fica apenas para listas de palavras, ver simula.c).
 */
#define _POSIX_C_SOURCE 200809L   /* isatty() e fileno() do POSIX, para o eco da entrada */
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include "io.h"

#define TAM_CELULA     (MAX_EST * (TAM_NOME + 1) + 3)
#define TAM_TOKEN      512
#define MAX_JSON_TRANS 16384    /* 2x um AFD completo de 256 estados e 32 simbolos */

static char msg[256];
static int ultimo_erro_linha = 0;

/* Monta erro associado a uma linha especifica do arquivo. */
static const char *erro_linha(int linha, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof msg, fmt, args);
    va_end(args);
    ultimo_erro_linha = linha;
    return msg;
}

/* ---------- validacao de nomes ---------- */

/* Caractere valido em nome de estado ou simbolo (sem espaco, controle ou '#'). */
static int char_valido(unsigned char c) {
    return c > ' ' && c != '#' && c != 127;
}

/* Nome de estado valido: nao vazio, ate TAM_NOME-1 bytes e apenas caracteres validos. */
static int nome_estado_valido(const char *s) {
    if (!*s || strlen(s) >= TAM_NOME) return 0;
    for (; *s; s++)
        if (!char_valido((unsigned char)*s)) return 0;
    return 1;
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
            if (!c || c == '\n') return TOK_ERRO;
            if (c == 'n') c = '\n';
            else if (c == 't') c = '\t';
            else if (c == 'r') c = '\r';
        }
        if (i >= (int)sizeof(lex->texto) - 1) return TOK_ERRO;
        lex->texto[i++] = c;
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
            return erro_linha(lex->tok_linha, "nome de estado muito longo '%s' (máximo %d caracteres)",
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

/* Le lista de palavras-teste (strings de ate TAM_PALAVRA - 1 caracteres). */
static const char *le_lista_palavras(JsonLex *lex, char lista[][TAM_PALAVRA], int max, int *n) {
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{'");
    *n = 0;
    json_lex_avanca(lex);
    if (lex->tok == fecha) { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada palavra de teste");
        if (*n >= max) return erro_linha(lex->tok_linha, "limite de palavras-teste excedido");
        if (strlen(lex->texto) >= TAM_PALAVRA)
            return erro_linha(lex->tok_linha, "palavra-teste muito longa (máximo %d caracteres)", TAM_PALAVRA - 1);
        strcpy(lista[(*n)++], lex->texto);
        json_lex_avanca(lex);
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        } else if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        else return erro_linha(lex->tok_linha, "esperado ',' ou fechamento de lista de palavras");
    }
    return NULL;
}

/* Copia string de transicao verificando tipo e limite de tamanho TAM_NOME. */
static const char *copia_item_trans(JsonLex *lex, char *dest, const char *msg_tipo) {
    if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "%s", msg_tipo);
    if (strlen(lex->texto) >= TAM_NOME)
        return erro_linha(lex->tok_linha, "elemento muito longo em transição '%s'", lex->texto);
    strcpy(dest, lex->texto);
    json_lex_avanca(lex);
    return NULL;
}

/* Le uma transicao individual no formato [origem, destino, simbolo]. */
static const char *le_uma_transicao(JsonLex *lex, TransicaoJson *t) {
    const char *err;
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{' para transição");
    t->linha = lex->tok_linha;
    json_lex_avanca(lex);
    if ((err = copia_item_trans(lex, t->orig, "esperada origem da transição"))) return err;
    if (lex->tok != ',') return erro_linha(lex->tok_linha, "esperada vírgula após origem");
    json_lex_avanca(lex);
    if ((err = copia_item_trans(lex, t->dest, "esperado destino da transição"))) return err;
    if (lex->tok != ',') return erro_linha(lex->tok_linha, "esperada vírgula após destino");
    json_lex_avanca(lex);
    if ((err = copia_item_trans(lex, t->simb, "esperado símbolo da transição"))) return err;
    if (lex->tok != fecha)
        return erro_linha(lex->tok_linha, "transição deve ter exatamente 3 elementos [origem, destino, símbolo]");
    json_lex_avanca(lex);
    return NULL;
}

/* Le conjunto de transicoes contendo triplas [origem, destino, simbolo]. */
static const char *le_transicoes_json(JsonLex *lex, TransicaoJson *trans, int max, int *n) {
    int fecha = (lex->tok == '[') ? ']' : (lex->tok == '{') ? '}' : 0;
    if (!fecha) return erro_linha(lex->tok_linha, "esperado '[' ou '{' em transições");
    *n = 0;
    json_lex_avanca(lex);
    if (lex->tok == fecha) { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (*n >= max) return erro_linha(lex->tok_linha, "limite de transições atingido (máximo %d)", max);
        const char *err = le_uma_transicao(lex, &trans[*n]);
        if (err) return err;
        (*n)++;
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        } else if (lex->tok == fecha) { json_lex_avanca(lex); break; }
        else return erro_linha(lex->tok_linha, "esperado ',' ou fechamento de transições");
    }
    return NULL;
}

/* Trata um campo ("aceitas" ou "rejeitadas") dentro de palavras-teste. */
static const char *trata_campo_pt(JsonLex *lex, PalavrasTeste *pt, int *tem_ac, int *tem_rej) {
    int lch = lex->tok_linha;
    int eh_ac = strcmp(lex->texto, "aceitas") == 0;
    int eh_rej = strcmp(lex->texto, "rejeitadas") == 0;
    if (!eh_ac && !eh_rej)
        return erro_linha(lch, "chave desconhecida '%s' em palavras-teste", lex->texto);
    if ((eh_ac && *tem_ac) || (eh_rej && *tem_rej))
        return erro_linha(lch, "chave repetida '%s' em palavras-teste", lex->texto);
    json_lex_avanca(lex);
    if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' após chave");
    json_lex_avanca(lex);
    if (eh_ac) { *tem_ac = 1; return le_lista_palavras(lex, pt->aceitas, MAX_PALAVRAS, &pt->n_aceitas); }
    *tem_rej = 1;
    return le_lista_palavras(lex, pt->rejeitadas, MAX_PALAVRAS, &pt->n_rejeitadas);
}

/* Le o objeto opcional palavras-teste ("aceitas" e "rejeitadas"). */
static const char *le_palavras_teste(JsonLex *lex, PalavrasTeste *pt) {
    int tem_ac = 0, tem_rej = 0;
    if (lex->tok != '{') return erro_linha(lex->tok_linha, "esperado '{' em palavras-teste");
    json_lex_avanca(lex);
    pt->n_aceitas = 0;
    pt->n_rejeitadas = 0;
    if (lex->tok == '}') { json_lex_avanca(lex); return NULL; }
    for (;;) {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada chave em palavras-teste");
        const char *err = trata_campo_pt(lex, pt, &tem_ac, &tem_rej);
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
    if (n > MAX_SIM) return erro_linha(linha, "mais de %d símbolos", MAX_SIM);
    for (int i = 0; i < n; i++) {
        unsigned char c = (unsigned char)alfa[i][0];
        if (strlen(alfa[i]) != 1 || c == '&' || !char_valido(c) || c >= 128)
            return erro_linha(linha, "símbolo inválido '%s' (use 1 caractere ASCII; '&', 'λ' e 'ε' são reservados para lambda)", alfa[i]);
        if (auto_indice_simbolo(a, alfa[i][0]) >= 0)
            return erro_linha(linha, "símbolo repetido '%s'", alfa[i]);
        auto_adiciona_simbolo(a, alfa[i][0]);
    }
    return NULL;
}

/* Valida e cadastra nomes de estados no automato. */
static const char *valida_estados(Automato *a, char est[][TAM_NOME], int n, int linha) {
    if (n == 0) return erro_linha(linha, "nenhum estado declarado");
    if (n > MAX_EST) return erro_linha(linha, "mais de %d estados", MAX_EST);
    for (int i = 0; i < n; i++) {
        if (!nome_estado_valido(est[i]))
            return erro_linha(linha, "nome de estado inválido '%s'", est[i]);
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
        if (q < 0) return erro_linha(l_ini, "estado não declarado '%s'", ini[i]);
        conj_poe(&a->ini, q);
    }
    for (int i = 0; i < n_fin; i++) {
        int q = auto_indice_estado(a, fin[i]);
        if (q < 0) return erro_linha(l_fin, "estado não declarado '%s'", fin[i]);
        conj_poe(&a->fin, q);
    }
    return NULL;
}

/* Simbolo de transicao vazia: "&" (padrao, usado na exportacao), "λ" ou "ε" (UTF-8). */
static int simbolo_lambda(const char *s) {
    return strcmp(s, "&") == 0 || strcmp(s, "\xCE\xBB") == 0 || strcmp(s, "\xCE\xB5") == 0;
}

/* Valida e cadastra transicoes coletadas no JSON. */
static const char *valida_transicoes(Automato *a, const TransicaoJson *trans, int n) {
    for (int i = 0; i < n; i++) {
        int q = auto_indice_estado(a, trans[i].orig);
        if (q < 0) return erro_linha(trans[i].linha, "estado não declarado '%s'", trans[i].orig);
        int d = auto_indice_estado(a, trans[i].dest);
        if (d < 0) return erro_linha(trans[i].linha, "estado não declarado '%s'", trans[i].dest);
        int s;
        if (simbolo_lambda(trans[i].simb)) s = LAMBDA;
        else if (strlen(trans[i].simb) != 1 || (s = auto_indice_simbolo(a, trans[i].simb[0])) < 0)
            return erro_linha(trans[i].linha, "símbolo fora do alfabeto '%s'", trans[i].simb);
        auto_adiciona_transicao(a, q, s, d);
    }
    return NULL;
}

/* Estrutura intermediaria para coletar dados do automato durante o parsing.
 * As transicoes ficam em um vetor static a parte (~1.6 MB), para nao zerar tudo a cada automato. */
static TransicaoJson trans_json[MAX_JSON_TRANS];

typedef struct {
    char alfa[MAX_SIM + 2][TAM_NOME];
    char est[MAX_EST + 2][TAM_NOME];
    char ini[MAX_EST + 2][TAM_NOME];
    char fin[MAX_EST + 2][TAM_NOME];
    char desc[TAM_TOKEN];
    TransicaoJson *trans;
    int n_alfa, n_est, n_ini, n_fin, n_trans;
    int tem_alfa, tem_est, tem_ini, tem_ini_sing, tem_fin, tem_trans, tem_pt, tem_desc;
    int l_alfa, l_est, l_ini, l_fin;
} AutomatoTemp;

/* Le um campo de conjunto unico (alfabeto, estados, iniciais ou finais). */
static const char *le_campo_conj(JsonLex *lex, const char *nome, int lch, int *tem, int *linha,
                                 char dest[][TAM_NOME], int max, int *n) {
    if (*tem) return erro_linha(lch, "chave repetida '%s'", nome);
    *tem = 1;
    *linha = lch;
    return le_conjunto_json(lex, dest, max, n);
}

/* "estados-iniciais" (padrao, conjunto) ou "estado-inicial" (singular, string).
 * Os dois aceitam string ou conjunto; usar os dois no mesmo automato e erro. */
static const char *le_iniciais(JsonLex *lex, AutomatoTemp *t, const char *chave, int lch) {
    int sing = strcmp(chave, "estado-inicial") == 0;
    int *tem = sing ? &t->tem_ini_sing : &t->tem_ini;
    if (*tem) return erro_linha(lch, "chave repetida '%s'", chave);
    if (sing ? t->tem_ini : t->tem_ini_sing)
        return erro_linha(lch, "use 'estados-iniciais' ou 'estado-inicial', não os dois no mesmo autômato");
    *tem = 1;
    t->l_ini = lch;
    if (lex->tok != TOK_STRING) return le_conjunto_json(lex, t->ini, MAX_EST + 1, &t->n_ini);
    if (strlen(lex->texto) >= TAM_NOME)
        return erro_linha(lex->tok_linha, "nome de estado muito longo '%s' (máximo %d caracteres)",
                          lex->texto, TAM_NOME - 1);
    strcpy(t->ini[0], lex->texto);
    t->n_ini = 1;
    json_lex_avanca(lex);
    return NULL;
}

/* "descricao": texto livre que vira o rotulo legivel do automato. */
static const char *le_descricao(JsonLex *lex, AutomatoTemp *t, int lch) {
    if (t->tem_desc) return erro_linha(lch, "chave repetida 'descricao'");
    if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "'descricao' deve ser uma string");
    t->tem_desc = 1;
    strcpy(t->desc, lex->texto);                        /* texto < TAM_TOKEN pelo lexico */
    json_lex_avanca(lex);
    return NULL;
}

/* Trata uma chave e seu respectivo valor dentro do objeto de um automato. */
static const char *trata_campo_json(JsonLex *lex, AutomatoTemp *t, PalavrasTeste *pt) {
    char chave[TAM_TOKEN];
    int lch = lex->tok_linha;
    strcpy(chave, lex->texto);
    json_lex_avanca(lex);
    if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' após chave");
    json_lex_avanca(lex);
    if (strcmp(chave, "alfabeto") == 0)
        return le_campo_conj(lex, chave, lch, &t->tem_alfa, &t->l_alfa, t->alfa, MAX_SIM + 1, &t->n_alfa);
    if (strcmp(chave, "estados") == 0)
        return le_campo_conj(lex, chave, lch, &t->tem_est, &t->l_est, t->est, MAX_EST + 1, &t->n_est);
    if (strcmp(chave, "estados-iniciais") == 0 || strcmp(chave, "estado-inicial") == 0)
        return le_iniciais(lex, t, chave, lch);
    if (strcmp(chave, "descricao") == 0)
        return le_descricao(lex, t, lch);
    if (strcmp(chave, "estados-finais") == 0)
        return le_campo_conj(lex, chave, lch, &t->tem_fin, &t->l_fin, t->fin, MAX_EST + 1, &t->n_fin);
    if (strcmp(chave, "transicoes") == 0) {
        if (t->tem_trans) return erro_linha(lch, "chave repetida 'transicoes'");
        t->tem_trans = 1;
        return le_transicoes_json(lex, t->trans, MAX_JSON_TRANS, &t->n_trans);
    }
    if (strcmp(chave, "palavras-teste") == 0) {
        if (t->tem_pt) return erro_linha(lch, "chave repetida 'palavras-teste'");
        t->tem_pt = 1;
        return le_palavras_teste(lex, pt);
    }
    return erro_linha(lch, "chave desconhecida '%s' no autômato", chave);
}

/* Verifica chaves obrigatorias e monta a struct Automato a partir dos dados lidos. */
static const char *monta_automato_json(Automato *a, AutomatoTemp *t, int l_fim) {
    const char *err;
    if (!t->tem_alfa) return erro_linha(l_fim, "faltou a chave 'alfabeto'");
    if (!t->tem_est) return erro_linha(l_fim, "faltou a chave 'estados'");
    if (!t->tem_ini && !t->tem_ini_sing)
        return erro_linha(l_fim, "faltou a chave 'estados-iniciais' (ou 'estado-inicial')");
    if (!t->tem_fin) return erro_linha(l_fim, "faltou a chave 'estados-finais'");
    if (!t->tem_trans) return erro_linha(l_fim, "faltou a chave 'transicoes'");
    auto_zera(a);
    auto_define_desc(a, t->desc);
    if ((err = valida_alfabeto(a, t->alfa, t->n_alfa, t->l_alfa))) return err;
    if ((err = valida_estados(a, t->est, t->n_est, t->l_est))) return err;
    if ((err = valida_iniciais_finais(a, t->ini, t->n_ini, t->l_ini, t->fin, t->n_fin, t->l_fin))) return err;
    return valida_transicoes(a, t->trans, t->n_trans);
}

/* Le as chaves de um automato em qualquer ordem e preenche a struct final.
 * *tem_pt diz se o objeto trouxe "palavras-teste" (para recusar outro bloco na raiz). */
static const char *le_automato_json(JsonLex *lex, Automato *a, PalavrasTeste *pt, int *tem_pt) {
    static AutomatoTemp t;
    static PalavrasTeste pt_local;
    memset(&t, 0, sizeof t);
    t.trans = trans_json;
    memset(&pt_local, 0, sizeof pt_local);
    if (lex->tok != '{') return erro_linha(lex->tok_linha, "esperado '{' no início do autômato");
    json_lex_avanca(lex);
    while (lex->tok != '}') {
        if (lex->tok != TOK_STRING) return erro_linha(lex->tok_linha, "esperada chave do autômato");
        const char *err = trata_campo_json(lex, &t, &pt_local);
        if (err) return err;
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == '}') break;
        } else if (lex->tok != '}') return erro_linha(lex->tok_linha, "esperado ',' ou '}'");
    }
    json_lex_avanca(lex);
    if (pt) *pt = pt_local;
    *tem_pt = t.tem_pt;
    return monta_automato_json(a, &t, lex->tok_linha);
}

/* "palavras-teste" na raiz, ao lado de "automato1" (como no quadro do professor): vale para o
 * automato imediatamente anterior no arquivo. Sem automato antes, ou se ele ja tem palavras-teste
 * (dentro do objeto ou em outro bloco na raiz), e erro. */
static const char *le_pt_raiz(JsonLex *lex, PalavrasTeste *testes, int tem_pt[],
                              char vistos[][TAM_AUTO_NOME], int n) {
    static PalavrasTeste descarte;                      /* chamador sem vetor de testes */
    int lch = lex->tok_linha;
    json_lex_avanca(lex);
    if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' após chave");
    json_lex_avanca(lex);
    if (n == 0)
        return erro_linha(lch, "'palavras-teste' fora de um autômato precisa vir logo depois dele");
    if (tem_pt[n - 1])
        return erro_linha(lch, "palavras-teste repetidas para o autômato '%s'", vistos[n - 1]);
    tem_pt[n - 1] = 1;
    return le_palavras_teste(lex, testes ? &testes[n - 1] : &descarte);
}

/* Le um par "nome": {automato} na raiz do JSON, rejeitando chaves duplicadas.
 * A chave "palavras-teste" na raiz pertence ao automato anterior (le_pt_raiz). */
static const char *le_entrada_raiz(JsonLex *lex, Automato *lista, char nomes[][TAM_AUTO_NOME],
                                   char vistos[][TAM_AUTO_NOME], int tem_pt[],
                                   PalavrasTeste *testes, int max, int *n) {
    int lch = lex->tok_linha;
    if (lex->tok != TOK_STRING) return erro_linha(lch, "esperado nome do autômato");
    if (strcmp(lex->texto, "palavras-teste") == 0) return le_pt_raiz(lex, testes, tem_pt, vistos, *n);
    if (strlen(lex->texto) == 0 || strlen(lex->texto) >= TAM_AUTO_NOME)
        return erro_linha(lch, "nome de autômato inválido ou muito longo '%s'", lex->texto);
    for (int i = 0; i < *n; i++)
        if (strcmp(vistos[i], lex->texto) == 0)
            return erro_linha(lch, "autômato repetido '%s'", lex->texto);
    if (*n >= IO_MAX_AUTOS)
        return erro_linha(lch, "limite de autômatos no arquivo excedido (máximo %d)", IO_MAX_AUTOS);
    if (*n >= max)                                      /* o chamador (menu) tem menos espaco livre */
        return erro_linha(lch, "o arquivo tem mais autômatos do que o espaço livre em memória (%d vaga%s)",
                          max, max == 1 ? "" : "s");
    strcpy(vistos[*n], lex->texto);
    json_lex_avanca(lex);
    if (lex->tok != ':') return erro_linha(lex->tok_linha, "esperado ':' após nome do autômato");
    json_lex_avanca(lex);
    const char *err = le_automato_json(lex, &lista[*n], testes ? &testes[*n] : NULL, &tem_pt[*n]);
    if (err) return err;
    if (nomes) strcpy(nomes[*n], vistos[*n]);
    (*n)++;
    return NULL;
}

/* Processa o objeto raiz do JSON carregando todos os automatos declarados. */
static const char *processa_raiz_json(JsonLex *lex, Automato *lista, char nomes[][TAM_AUTO_NOME],
                                      PalavrasTeste *testes, int max, int *n) {
    static char vistos[IO_MAX_AUTOS][TAM_AUTO_NOME];
    static int tem_pt[IO_MAX_AUTOS];
    if (lex->tok != '{') return erro_linha(lex->tok_linha, "JSON deve começar com '{'");
    json_lex_avanca(lex);
    *n = 0;
    while (lex->tok != '}' && lex->tok != TOK_FIM) {
        const char *err = le_entrada_raiz(lex, lista, nomes, vistos, tem_pt, testes, max, n);
        if (err) return err;
        if (lex->tok == ',') {
            json_lex_avanca(lex);
            if (lex->tok == '}') break;
        } else if (lex->tok != '}') return erro_linha(lex->tok_linha, "esperado ',' ou '}'");
    }
    if (lex->tok != '}') return erro_linha(lex->tok_linha, "JSON não finalizado com '}'");
    json_lex_avanca(lex);
    if (lex->tok != TOK_FIM) return erro_linha(lex->tok_linha, "conteúdo inesperado após fim do JSON");
    if (*n == 0) return erro_linha(lex->tok_linha, "nenhum autômato encontrado no arquivo");
    return NULL;
}

/* Carrega todo o conteudo de um arquivo para o buffer em memoria. */
static int carrega_buffer_json(const char *arq, char *buf, size_t tam) {
    FILE *f = fopen(arq, "rb");
    if (!f) {
        fprintf(stderr, "%s: não foi possível abrir o arquivo\n", arq);
        return 1;
    }
    size_t lidos = fread(buf, 1, tam - 1, f);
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
    return 0;
}

/* Leitura de arquivo .json preenchendo lista de automatos e palavras-teste. */
static int auto_le_json(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                        PalavrasTeste *testes, int max, int *n) {
    static char buf[2 * 1024 * 1024];
    JsonLex lex;
    if (carrega_buffer_json(arq, buf, sizeof buf) != 0) return 1;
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

/* Automatos so entram por .json; qualquer outra extensao e recusada com aviso. */
static int extensao_json(const char *arq) {
    const char *ext = strrchr(arq, '.');
    if (ext && strcmp(ext, ".json") == 0) return 1;
    fprintf(stderr, "%s: formato não suportado (autômatos só podem ser lidos de arquivos .json)\n", arq);
    return 0;
}

/* Le o primeiro automato de um arquivo .json. */
int auto_le(const char *arq, Automato *a) {
    static Automato lista[IO_MAX_AUTOS];
    int n = 0;
    if (!extensao_json(arq) || auto_le_json(arq, lista, NULL, NULL, IO_MAX_AUTOS, &n) != 0) return 1;
    *a = lista[0];
    return 0;
}

/* Le todos os automatos de um arquivo .json (ate max). */
int auto_le_arquivo(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                    PalavrasTeste *testes, int max, int *n) {
    if (!extensao_json(arq)) return 1;
    return auto_le_json(arq, lista, nomes, testes, max, n);
}

/* ---------- impressao ---------- */

/* Largura na tela, em caracteres: conta os bytes que nao sao de continuacao UTF-8 (10xxxxxx),
 * para que nomes como "∅" (3 bytes, 1 caractere) nao desalinhem a tabela. */
int texto_largura(const char *s) {
    int n = 0;
    for (; *s; s++)
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}
#define largura_texto texto_largura

/* Imprime s em exatamente w caracteres: completa com espacos ou, se nao couber,
 * corta (sem partir caractere UTF-8) e termina com "…". */
void texto_campo(const char *s, int w) {
    int n = texto_largura(s), k = 0;
    if (n <= w) {
        fputs(s, stdout);
        for (; n < w; n++) putchar(' ');
        return;
    }
    for (; *s; s++) {
        if (((unsigned char)*s & 0xC0) != 0x80 && ++k > w - 1) break;
        putchar(*s);
    }
    if (w > 0) fputs("…", stdout);
}

/* Com a entrada redirecionada (arquivo ou pipe) o terminal nao mostra o que foi "digitado":
 * repete a linha depois do prompt para a saida ficar legivel como uma sessao normal. */
void io_eco(const char *linha) {
    static int terminal = -1;
    if (terminal < 0) terminal = isatty(fileno(stdin));
    if (!terminal) printf("%s\n", linha);
}

/* Imprime s alinhado a esquerda em w caracteres (como "%-*s", mas medindo caracteres). */
static void imprime_campo(const char *s, int w) {
    fputs(s, stdout);
    for (int k = largura_texto(s); k < w; k++) putchar(' ');
}

/* Texto de um conjunto: "-" se vazio, "q1" se unitario, "{q0,q1}" se varios. */
static void conj_texto(const Automato *a, Conj c, char *buf) {
    int n = conj_conta(c), varios = n > 1;
    size_t len;
    strcpy(buf, n == 0 ? "-" : varios ? "{" : "");
    len = strlen(buf);
    for (CONJ_CADA(q, c)) {
        if (q >= a->n_est) break;
        size_t k = strlen(a->nome[q]);
        memcpy(buf + len, a->nome[q], k);           /* sem strcat: evita O(n^2) com 256 estados */
        len += k;
        if (--n > 0) buf[len++] = ',';
    }
    if (varios) buf[len++] = '}';
    buf[len] = '\0';
}

/* A coluna s aparece na tabela? Simbolos sempre; lambda so se alguem usa. */
static int mostra_coluna(const Automato *a, int s) {
    if (s < a->n_sim) return 1;
    return s == LAMBDA && auto_tem_lambda(a);
}

/* Largura comum das colunas: o maior texto (em caracteres) entre nomes e celulas. */
static int largura(const Automato *a) {
    char cel[TAM_CELULA];
    int w = 1, lambda = auto_tem_lambda(a);
    for (int q = 0; q < a->n_est; q++) {
        if (largura_texto(a->nome[q]) > w) w = largura_texto(a->nome[q]);
        for (int s = 0; s <= LAMBDA; s++) {
            if (s >= a->n_sim && !(s == LAMBDA && lambda)) continue;
            conj_texto(a, a->delta[q][s], cel);
            if (largura_texto(cel) > w) w = largura_texto(cel);
        }
    }
    return w;
}

/* Uma linha da tabela: marcador (-> inicial, * final), nome e uma celula por coluna. */
static void imprime_linha(const Automato *a, int q, int w, int lambda) {
    char cel[TAM_CELULA];
    int ini = (int)CONJ_TEM(a->ini, q), fin = (int)CONJ_TEM(a->fin, q);
    printf("%s ", ini && fin ? "->*" : ini ? "-> " : fin ? "  *" : "   ");
    imprime_campo(a->nome[q], w);
    for (int s = 0; s <= LAMBDA; s++) {
        if (s >= a->n_sim && !(s == LAMBDA && lambda)) continue;
        conj_texto(a, a->delta[q][s], cel);
        fputs(" | ", stdout);
        imprime_campo(cel, w);
    }
    printf("\n");
}

/* Imprime descricao (se houver), alfabeto, iniciais, finais e a tabela de transicao. */
void auto_imprime(const Automato *a) {
    if (a->desc[0]) printf("Descrição: %s\n", a->desc);
    auto_imprime_tabela(a);
}

/* Alfabeto, iniciais, finais e a tabela de transicao (sem a descricao). */
void auto_imprime_tabela(const Automato *a) {
    char cel[TAM_CELULA];
    int w = largura(a), lambda = auto_tem_lambda(a);
    printf("Alfabeto:");
    for (int s = 0; s < a->n_sim; s++) printf(" %c", a->alfa[s]);
    conj_texto(a, a->ini, cel);
    printf("\nIniciais: %s\n", cel);
    conj_texto(a, a->fin, cel);
    printf("Finais:   %s\n\n%3s %-*s", cel, "", w, "");
    for (int s = 0; s <= LAMBDA; s++)
        if (mostra_coluna(a, s)) printf(" | %-*c", w, s == LAMBDA ? '&' : a->alfa[s]);
    printf("\n");
    for (int q = 0; q < a->n_est; q++) imprime_linha(a, q, w, lambda);
    printf("(-> inicial, * final, & lambda, - sem transição)\n");
}
