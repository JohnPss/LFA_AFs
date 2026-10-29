/* simula.h - teste de palavras (item 5). Dono: P4 */
#ifndef SIMULA_H
#define SIMULA_H

#include "automato.h"
#include "io.h"

int  aceita(const Automato *a, const char *palavra);   /* 1 aceita, 0 rejeita */
int  testa_palavras_automato(const Automato *a, const PalavrasTeste *t);
void testa_terminal(const Automato *a);
int  testa_arquivo(const Automato *a, const char *arq);

#endif
