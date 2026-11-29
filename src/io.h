/* io.h - leitura de automatos (.json) e impressao em tabela. Dono: P1 */
#ifndef IO_H
#define IO_H

#include <stdio.h>
#include "automato.h"

#define MAX_PALAVRAS  64
#define TAM_PALAVRA   128
#define TAM_AUTO_NOME 64
#define IO_MAX_AUTOS  64    /* automatos por arquivo .json */

typedef struct {
    int n_aceitas;
    int n_rejeitadas;
    char aceitas[MAX_PALAVRAS][TAM_PALAVRA];
    char rejeitadas[MAX_PALAVRAS][TAM_PALAVRA];
} PalavrasTeste;

/* Contrato: so .json (outra extensao e recusada com aviso). Devolvem 0 em sucesso e != 0 em
 * erro, com mensagem arquivo:linha em stderr. auto_le carrega o primeiro automato do arquivo;
 * auto_le_arquivo carrega todos (ate `max` e IO_MAX_AUTOS) e preenche `*n`, `nomes` e `testes`
 * (podem ser NULL). A "descricao" opcional vai para Automato.desc; "palavras-teste" pode estar
 * dentro do automato ou na raiz, logo depois dele (vale para o automato anterior). */
int  auto_le(const char *arq, Automato *a);       /* 0 = ok; != 0 erro */
int  auto_le_arquivo(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                     PalavrasTeste *testes, int max, int *n);
void auto_imprime(const Automato *a);             /* descricao + tabela de transicao legivel */
void auto_imprime_tabela(const Automato *a);      /* so alfabeto, iniciais, finais e tabela */

/* Texto na tela (UTF-8): largura em caracteres e campo de w caracteres (corta com "…"). */
int  texto_largura(const char *s);
void texto_campo(const char *s, int w);
/* Repete a linha lida quando a entrada nao e um terminal (sessao legivel com pipe/arquivo). */
void io_eco(const char *linha);

#endif
