#include <stdio.h>
#include <string.h>
#include "automato.h"

/* ---------- conjuntos ---------- */

/* Indice do bit mais baixo de x (x != 0). */
static int bit_baixo(unsigned long long x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_ctzll(x);
#else
    int i = 0;
    while (!(x & 1ULL)) { x >>= 1; i++; }
    return i;
#endif
}

/* Conta os bits ligados: x & (x - 1) apaga o bit mais baixo a cada volta. */
int conj_conta(Conj c) {
    int n = 0;
    for (int k = 0; k < CONJ_PALAVRAS; k++) {
        unsigned long long x = c.w[k];
        while (x) {
            x &= x - 1;
            n++;
        }
    }
    return n;
}

/* Menor estado do conjunto (em um AFD, o unico destino de delta[q][a]). */
int conj_primeiro(Conj c) { return conj_proximo(c, 0); }

/* Menor elemento >= i, pulando palavras vazias inteiras; -1 se nao houver. */
int conj_proximo(Conj c, int i) {
    if (i < 0) i = 0;
    if (i >= MAX_EST) return -1;
    int k = i >> 6;
    unsigned long long x = c.w[k] & (~0ULL << (i & 63));
    for (;;) {
        if (x) return (k << 6) + bit_baixo(x);
        if (++k >= CONJ_PALAVRAS) return -1;
        x = c.w[k];
    }
}

/* {0, ..., n-1}, palavra a palavra (sem deslocar 1ULL por 64, que e indefinido em C). */
Conj conj_todos(int n) {
    Conj c = CONJ_VAZIO;
    if (n > MAX_EST) n = MAX_EST;
    for (int k = 0; k < CONJ_PALAVRAS && n > 0; k++, n -= 64)
        c.w[k] = n >= 64 ? ~0ULL : (1ULL << n) - 1;
    return c;
}

/* ---------- criacao ---------- */

/* Zera tudo: sem estados, sem simbolos, sem transicoes. */
void auto_zera(Automato *a) { memset(a, 0, sizeof *a); }

/* Copia completa (a struct nao tem ponteiros, entao atribuir basta). */
void auto_copia(const Automato *src, Automato *dst) { *dst = *src; }

/* Novo estado sem transicoes, nao inicial e nao final. Nomes longos sao truncados. */
int auto_adiciona_estado(Automato *a, const char *nome) {
    int q = a->n_est;
    if (q < 0 || q >= MAX_EST) return -1;
    snprintf(a->nome[q], TAM_NOME, "%s", nome);
    memset(a->delta[q], 0, sizeof a->delta[q]);
    conj_tira(&a->ini, q);
    conj_tira(&a->fin, q);
    a->n_est++;
    return q;
}

/* Novo simbolo no fim do alfabeto (nao verifica repeticao: quem chama verifica). */
int auto_adiciona_simbolo(Automato *a, char c) {
    if (a->n_sim < 0 || a->n_sim >= MAX_SIM) return -1;
    a->alfa[a->n_sim] = c;
    return a->n_sim++;
}

/* Liga o bit de dest em delta[q][s]. Ignora indices fora dos limites; repetir nao muda nada. */
void auto_adiciona_transicao(Automato *a, int q, int s, int dest) {
    if (q < 0 || q >= MAX_EST || s < 0 || s > LAMBDA || dest < 0 || dest >= MAX_EST) return;
    conj_poe(&a->delta[q][s], dest);
}

/* Gera um nome que ainda nao existe: "base", depois "base_", "base__"...
 * Se chegar ao limite de TAM_NOME, troca os ultimos caracteres por 00..99 e depois
 * por 100..999: sao 1000 nomes diferentes e ha no maximo MAX_EST estados, entao algum
 * esta livre. */
void auto_nome_unico(const Automato *a, const char *base, char nome[TAM_NOME]) {
    size_t n;
    snprintf(nome, TAM_NOME, "%s", base);
    n = strlen(nome);
    while (auto_indice_estado(a, nome) >= 0 && n < TAM_NOME - 1) {
        nome[n++] = '_';
        nome[n] = '\0';
    }
    for (int k = 0; k < 1000 && auto_indice_estado(a, nome) >= 0; k++) {
        /* sem snprintf: k < 1000 sempre cabe em 2 ou 3 digitos */
        if (k >= 100) nome[TAM_NOME - 4] = (char)('0' + k / 100);
        nome[TAM_NOME - 3] = (char)('0' + k / 10 % 10);
        nome[TAM_NOME - 2] = (char)('0' + k % 10);
        nome[TAM_NOME - 1] = '\0';
    }
}

/* Copia a descricao cortando em TAM_DESC - 1 bytes sem deixar um caractere UTF-8 pela metade. */
void auto_define_desc(Automato *a, const char *desc) {
    size_t n;
    snprintf(a->desc, TAM_DESC, "%s", desc ? desc : "");
    for (char *p = a->desc; *p; p++)                  /* \n, \r, \t... viram espaco (1 linha na tela) */
        if ((unsigned char)*p < 0x20) *p = ' ';
    n = strlen(a->desc);
    /* cortou no meio de um caractere se o proximo byte do original e de continuacao (10xxxxxx) */
    if (n < TAM_DESC - 1 || ((unsigned char)desc[n] & 0xC0) != 0x80) return;
    while (n > 0 && ((unsigned char)a->desc[n - 1] & 0xC0) == 0x80) n--;
    if (n > 0) n--;                                   /* byte inicial do caractere cortado */
    a->desc[n] = '\0';
}

/* ---------- consulta ---------- */

/* Posicao do simbolo no alfabeto, ou -1 se nao existe (busca linear: no maximo MAX_SIM simbolos). */
int auto_indice_simbolo(const Automato *a, char c) {
    for (int i = 0; i < a->n_sim; i++)
        if (a->alfa[i] == c) return i;
    return -1;
}

/* Posicao do estado com esse nome, ou -1 se nao existe (busca linear: no maximo MAX_EST estados). */
int auto_indice_estado(const Automato *a, const char *nome) {
    for (int i = 0; i < a->n_est; i++)
        if (strcmp(a->nome[i], nome) == 0) return i;
    return -1;
}

/* AFD: um unico inicial, sem lambda, no maximo 1 destino por (estado, simbolo). */
int auto_e_afd(const Automato *a) {
    if (conj_conta(a->ini) != 1) return 0;
    for (int q = 0; q < a->n_est; q++) {
        if (!conj_e_vazio(a->delta[q][LAMBDA])) return 0;
        for (int s = 0; s < a->n_sim; s++)
            if (conj_conta(a->delta[q][s]) > 1) return 0;
    }
    return 1;
}

/* Completo: nenhum (q, a) sem destino. Junto com auto_e_afd = "AFD completo". */
int auto_e_completo(const Automato *a) {
    for (int q = 0; q < a->n_est; q++)
        for (int s = 0; s < a->n_sim; s++)
            if (conj_e_vazio(a->delta[q][s])) return 0;
    return 1;
}

/* Alguma transicao-lambda? */
int auto_tem_lambda(const Automato *a) {
    for (int q = 0; q < a->n_est; q++)
        if (!conj_e_vazio(a->delta[q][LAMBDA])) return 1;
    return 0;
}
