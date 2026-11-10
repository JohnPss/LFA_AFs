#include <stdio.h>
#include <string.h>
#include "automato.h"

/* ---------- conjuntos ---------- */

/* Conta os bits ligados: c & (c - 1) apaga o bit mais baixo a cada volta. */
int conj_conta(Conj c) {
    int n = 0;
    while (c) {
        c &= c - 1;
        n++;
    }
    return n;
}

/* Menor estado do conjunto (em um AFD, o unico destino de delta[q][a]). */
int conj_primeiro(Conj c) {
    for (int i = 0; i < MAX_EST; i++)
        if (CONJ_TEM(c, i)) return i;
    return -1;
}

/* {0, ..., n-1}. Deslocar 1ULL por < 0 ou >= 64 e indefinido em C, por isso os casos especiais. */
Conj conj_todos(int n) {
    if (n <= 0) return CONJ_VAZIO;
    if (n >= MAX_EST) return ~0ULL;
    return CONJ_UNITARIO(n) - 1;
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
    a->ini &= ~CONJ_UNITARIO(q);
    a->fin &= ~CONJ_UNITARIO(q);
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
    a->delta[q][s] |= CONJ_UNITARIO(dest);
}

/* Gera um nome que ainda nao existe: "base", depois "base_", "base__"...
 * Se chegar ao limite de TAM_NOME, troca os 2 ultimos caracteres por 00, 01, ..., 99:
 * sao 100 nomes diferentes e ha no maximo MAX_EST estados, entao algum esta livre. */
void auto_nome_unico(const Automato *a, const char *base, char nome[TAM_NOME]) {
    size_t n;
    snprintf(nome, TAM_NOME, "%s", base);
    n = strlen(nome);
    while (auto_indice_estado(a, nome) >= 0 && n < TAM_NOME - 1) {
        nome[n++] = '_';
        nome[n] = '\0';
    }
    for (int k = 0; k < 100 && auto_indice_estado(a, nome) >= 0; k++) {
        nome[TAM_NOME - 3] = (char)('0' + k / 10);   /* sem snprintf: k < 100 sempre cabe em 2 digitos */
        nome[TAM_NOME - 2] = (char)('0' + k % 10);
        nome[TAM_NOME - 1] = '\0';
    }
}

/* ---------- consulta ---------- */

/* Posicao do simbolo no alfabeto, ou -1 se nao existe (busca linear: no maximo 16 simbolos). */
int auto_indice_simbolo(const Automato *a, char c) {
    for (int i = 0; i < a->n_sim; i++)
        if (a->alfa[i] == c) return i;
    return -1;
}

/* Posicao do estado com esse nome, ou -1 se nao existe (busca linear: no maximo 64 estados). */
int auto_indice_estado(const Automato *a, const char *nome) {
    for (int i = 0; i < a->n_est; i++)
        if (strcmp(a->nome[i], nome) == 0) return i;
    return -1;
}

/* AFD: um unico inicial, sem lambda, no maximo 1 destino por (estado, simbolo). */
int auto_e_afd(const Automato *a) {
    if (conj_conta(a->ini) != 1) return 0;
    for (int q = 0; q < a->n_est; q++) {
        if (a->delta[q][LAMBDA]) return 0;
        for (int s = 0; s < a->n_sim; s++)
            if (conj_conta(a->delta[q][s]) > 1) return 0;
    }
    return 1;
}

/* Completo: nenhum (q, a) sem destino. Junto com auto_e_afd = "AFD completo". */
int auto_e_completo(const Automato *a) {
    for (int q = 0; q < a->n_est; q++)
        for (int s = 0; s < a->n_sim; s++)
            if (a->delta[q][s] == 0) return 0;
    return 1;
}
