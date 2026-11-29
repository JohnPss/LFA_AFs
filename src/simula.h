/* simula.h - teste de palavras (item 5). Dono: P4 */
#ifndef SIMULA_H
#define SIMULA_H

#include "automato.h"
#include "io.h"

/* Contrato: funciona para AFD, AFN e AFN-lambda (simula o conjunto de estados). A palavra
 * vazia e epsilon (no terminal e no .txt: linha vazia, "&" ou "ε" sozinhos); simbolo fora do
 * alfabeto rejeita a palavra (os modos interativos avisam).
 * testa_palavras_automato devolve quantas palavras-teste falharam (0 = todas bateram);
 * testa_arquivo devolve != 0 se o arquivo de palavras nao puder ser lido. */
int  aceita(const Automato *a, const char *palavra);   /* 1 aceita, 0 rejeita */
int  testa_palavras_automato(const Automato *a, const PalavrasTeste *t);
void testa_terminal(const Automato *a);
int  testa_arquivo(const Automato *a, const char *arq);

#endif
