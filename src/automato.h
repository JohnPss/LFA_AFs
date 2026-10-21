/* automato.h - tipo unico que representa AFD, AFN e AFN-lambda.
 *
 * Conjunto de estados = bitmask (Conj): o bit i ligado significa que o
 * estado i pertence ao conjunto. Uniao = |, intersecao = &,
 * pertence = CONJ_TEM(c, i). Por isso o limite e de 64 estados (MAX_EST).
 *
 * delta[q][s] guarda o CONJUNTO de destinos de (q, s):
 *   - em um AFD esse conjunto tem no maximo 1 elemento;
 *   - a coluna LAMBDA guarda as transicoes-lambda ('&' no arquivo).
 *
 * Nada aqui usa malloc: tudo vive dentro da struct.
 */
#ifndef AUTOMATO_H
#define AUTOMATO_H

#define MAX_EST 64          /* limite imposto pelo bitmask de 64 bits */
#define MAX_SIM 16          /* simbolos do alfabeto */
#define LAMBDA  MAX_SIM     /* coluna extra de delta usada para transicoes-lambda */
#define TAM_NOME 32         /* nomes de estado tem no maximo 31 caracteres */

typedef unsigned long long Conj;

typedef struct {
    int  n_est, n_sim;
    char nome[MAX_EST][TAM_NOME];       /* nome de cada estado */
    char alfa[MAX_SIM];                 /* simbolos do alfabeto */
    Conj ini, fin;                      /* conjuntos de estados iniciais e finais */
    Conj delta[MAX_EST][MAX_SIM + 1];   /* delta[q][a] = conjunto de destinos */
} Automato;

/* helpers de conjunto (bitmask) */
#define CONJ_VAZIO          0ULL
#define CONJ_UNITARIO(i)    (1ULL << (i))
#define CONJ_TEM(c, i)      (((c) >> (i)) & 1ULL)

int  conj_conta(Conj c);        /* quantos estados ha no conjunto */
int  conj_primeiro(Conj c);     /* menor indice do conjunto; -1 se vazio */
Conj conj_todos(int n);         /* conjunto {0, ..., n-1}, sem shift indefinido quando n = 64 */

/* criacao */
void auto_zera(Automato *a);
void auto_copia(const Automato *src, Automato *dst);
int  auto_adiciona_estado(Automato *a, const char *nome);  /* indice do novo estado; -1 se cheio */
int  auto_adiciona_simbolo(Automato *a, char c);           /* indice do novo simbolo; -1 se cheio */
void auto_adiciona_transicao(Automato *a, int q, int s, int dest);  /* s pode ser LAMBDA */
void auto_nome_unico(const Automato *a, const char *base, char nome[TAM_NOME]); /* base, base_, base__... */

/* consulta */
int  auto_indice_simbolo(const Automato *a, char c);          /* -1 se nao existe */
int  auto_indice_estado(const Automato *a, const char *nome); /* -1 se nao existe */
int  auto_e_afd(const Automato *a);         /* 1 inicial, sem lambda, <= 1 destino por (q, a) */
int  auto_e_completo(const Automato *a);    /* todo (q, a) tem pelo menos 1 destino */

#endif
