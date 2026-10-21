/* io.h - leitura do .txt e impressao em tabela. Dono: P1 */
#ifndef IO_H
#define IO_H
#include <stdio.h>
#include "automato.h"
int  auto_le(const char *arq, Automato *a);       /* 0 = ok; != 0 erro (mensagem em stderr com n. da linha) */
void auto_imprime(const Automato *a);             /* tabela de transicao legivel */
#endif
