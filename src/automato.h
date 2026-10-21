/* automato.h - tipo unico que representa AFD, AFN e AFN-lambda.
 * Conjunto de estados = bitmask: bit i ligado => estado i pertence ao conjunto. */
#ifndef AUTOMATO_H
#define AUTOMATO_H

#define MAX_EST 64          /* limite imposto pelo bitmask de 64 bits */
#define MAX_SIM 16          /* simbolos do alfabeto */
#define LAMBDA  MAX_SIM     /* coluna extra de delta usada para transicoes-lambda */
#define TAM_NOME 32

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

void auto_zera(Automato *a);
int  auto_indice_simbolo(const Automato *a, char c);   /* -1 se nao existe */
int  auto_indice_estado(const Automato *a, const char *nome); /* -1 se nao existe */
int  auto_e_afd(const Automato *a);                    /* 1 se deterministico, completo ou nao (sem lambda, 1 inicial, <=1 destino) */
int  auto_e_completo(const Automato *a);               /* 1 se todo (q,a) tem exatamente 1 destino */

#endif
