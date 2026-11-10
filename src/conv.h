/* conv.h - conversoes entre tipos de automato. Item 1: P1. Itens 2 e 3: P2 */
#ifndef CONV_H
#define CONV_H
#include "automato.h"
/* Contrato: devolvem 0 em sucesso e != 0 em erro (mensagem em stderr, ex.: o resultado
 * passaria de MAX_EST estados); `in` nunca e alterado e `out` so vale se retornar 0. */
int  multi_ini_para_afnlambda(const Automato *in, Automato *out);  /* item 1 */
Conj fecho_lambda(const Automato *a, Conj s);                      /* apoio do item 2 */
int  afnlambda_para_afn(const Automato *in, Automato *out);        /* item 2 */
int  afn_para_afd(const Automato *in, Automato *out);              /* item 3 */
#endif
