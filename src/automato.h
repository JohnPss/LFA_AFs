/* automato.h - tipo unico que representa AFD, AFN e AFN-lambda.
 *
 * Conjunto de estados = bitset (Conj): CONJ_PALAVRAS palavras de 64 bits;
 * o bit i ligado significa que o estado i pertence ao conjunto. As operacoes
 * de conjunto sao funcoes (conj_uniao, conj_inter, conj_igual...) porque C
 * nao tem operadores para structs. Com 4 palavras cabem 256 estados (MAX_EST).
 *
 * delta[q][s] guarda o CONJUNTO de destinos de (q, s):
 *   - em um AFD esse conjunto tem no maximo 1 elemento;
 *   - a coluna LAMBDA guarda as transicoes-lambda ('&' no arquivo).
 *
 * Nada aqui usa malloc: tudo vive dentro da struct (cerca de 280 KB; as
 * funcoes da biblioteca guardam suas copias de trabalho em variaveis static,
 * fora da pilha).
 */
#ifndef AUTOMATO_H
#define AUTOMATO_H

#define MAX_EST 256         /* estados: 4 palavras de 64 bits no bitset */
#define MAX_SIM 32          /* simbolos do alfabeto */
#define LAMBDA  MAX_SIM     /* coluna extra de delta usada para transicoes-lambda */
#define TAM_NOME 32         /* nomes de estado tem no maximo 31 caracteres */
#define TAM_DESC 128        /* descricao legivel ("descricao" no JSON), ate 127 bytes */

#define CONJ_PALAVRAS ((MAX_EST + 63) / 64)

typedef struct {
    unsigned long long w[CONJ_PALAVRAS];
} Conj;

typedef struct {
    int  n_est, n_sim;
    char desc[TAM_DESC];                /* descricao opcional ("" = sem descricao) */
    char nome[MAX_EST][TAM_NOME];       /* nome de cada estado */
    char alfa[MAX_SIM];                 /* simbolos do alfabeto */
    Conj ini, fin;                      /* conjuntos de estados iniciais e finais */
    Conj delta[MAX_EST][MAX_SIM + 1];   /* delta[q][a] = conjunto de destinos */
} Automato;

/* ---------- helpers de conjunto (bitset) ---------- */
#define CONJ_VAZIO          ((Conj){{0}})
#define CONJ_UNITARIO(i)    conj_unitario(i)
#define CONJ_TEM(c, i)      (((c).w[(unsigned)(i) >> 6] >> ((unsigned)(i) & 63u)) & 1ULL)

/* {i}; indice fora de 0..MAX_EST-1 da o conjunto vazio. */
static inline Conj conj_unitario(int i) {
    Conj c = CONJ_VAZIO;
    if (i >= 0 && i < MAX_EST) c.w[i >> 6] = 1ULL << (i & 63);
    return c;
}

/* Liga / desliga o elemento i (ignora indice fora dos limites). */
static inline void conj_poe(Conj *c, int i) {
    if (i >= 0 && i < MAX_EST) c->w[i >> 6] |= 1ULL << (i & 63);
}
static inline void conj_tira(Conj *c, int i) {
    if (i >= 0 && i < MAX_EST) c->w[i >> 6] &= ~(1ULL << (i & 63));
}

/* *a = *a uniao b */
static inline void conj_une(Conj *a, Conj b) {
    for (int k = 0; k < CONJ_PALAVRAS; k++) a->w[k] |= b.w[k];
}
static inline Conj conj_uniao(Conj a, Conj b) {
    conj_une(&a, b);
    return a;
}
static inline Conj conj_inter(Conj a, Conj b) {
    for (int k = 0; k < CONJ_PALAVRAS; k++) a.w[k] &= b.w[k];
    return a;
}
/* a - b (elementos de a que nao estao em b) */
static inline Conj conj_menos(Conj a, Conj b) {
    for (int k = 0; k < CONJ_PALAVRAS; k++) a.w[k] &= ~b.w[k];
    return a;
}
static inline int conj_igual(Conj a, Conj b) {
    for (int k = 0; k < CONJ_PALAVRAS; k++)
        if (a.w[k] != b.w[k]) return 0;
    return 1;
}
static inline int conj_e_vazio(Conj c) {
    for (int k = 0; k < CONJ_PALAVRAS; k++)
        if (c.w[k]) return 0;
    return 1;
}
/* a e b tem algum elemento em comum? */
static inline int conj_intersecta(Conj a, Conj b) {
    for (int k = 0; k < CONJ_PALAVRAS; k++)
        if (a.w[k] & b.w[k]) return 1;
    return 0;
}

int  conj_conta(Conj c);        /* quantos estados ha no conjunto */
int  conj_primeiro(Conj c);     /* menor indice do conjunto; -1 se vazio */
int  conj_proximo(Conj c, int i); /* menor indice >= i do conjunto; -1 se nao ha */
Conj conj_todos(int n);         /* conjunto {0, ..., n-1} (n >= MAX_EST: todos) */

/* Percorre os elementos de c em ordem crescente: for (CONJ_CADA(q, c)) { ... } */
#define CONJ_CADA(q, c) int q = conj_primeiro(c); q >= 0; q = conj_proximo((c), q + 1)

/* criacao */
void auto_zera(Automato *a);
void auto_copia(const Automato *src, Automato *dst);
int  auto_adiciona_estado(Automato *a, const char *nome);  /* indice do novo estado; -1 se cheio */
int  auto_adiciona_simbolo(Automato *a, char c);           /* indice do novo simbolo; -1 se cheio */
void auto_adiciona_transicao(Automato *a, int q, int s, int dest);  /* s pode ser LAMBDA */
void auto_nome_unico(const Automato *a, const char *base, char nome[TAM_NOME]); /* base, base_, base__... */
void auto_define_desc(Automato *a, const char *desc);      /* copia (cortando em TAM_DESC-1 sem partir UTF-8) */

/* consulta */
int  auto_indice_simbolo(const Automato *a, char c);          /* -1 se nao existe */
int  auto_indice_estado(const Automato *a, const char *nome); /* -1 se nao existe */
int  auto_e_afd(const Automato *a);         /* 1 inicial, sem lambda, <= 1 destino por (q, a) */
int  auto_e_completo(const Automato *a);    /* todo (q, a) tem pelo menos 1 destino */
int  auto_tem_lambda(const Automato *a);    /* alguma transicao-lambda? */

#endif
