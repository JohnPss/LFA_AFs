/* io.h - leitura de arquivos (.json e .txt legado) e impressao em tabela. Dono: P1 */
#ifndef IO_H
#define IO_H

#include <stdio.h>
#include "automato.h"

#define MAX_PALAVRAS  64
#define TAM_PALAVRA   128
#define TAM_AUTO_NOME 64

typedef struct {
    int n_aceitas;
    int n_rejeitadas;
    char aceitas[MAX_PALAVRAS][TAM_PALAVRA];
    char rejeitadas[MAX_PALAVRAS][TAM_PALAVRA];
} PalavrasTeste;

/* Contrato: o formato vem da extensao (.json ou .txt legado). Devolvem 0 em sucesso e != 0 em
 * erro, com mensagem arquivo:linha em stderr. auto_le carrega o primeiro automato do arquivo;
 * auto_le_arquivo carrega todos (ate `max`) e preenche `*n`, `nomes` e `testes` (podem ser NULL). */
int  auto_le(const char *arq, Automato *a);       /* 0 = ok; != 0 erro */
int  auto_le_arquivo(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                     PalavrasTeste *testes, int max, int *n);
void auto_imprime(const Automato *a);             /* tabela de transicao legivel */

#endif
