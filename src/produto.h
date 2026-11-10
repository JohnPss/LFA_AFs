/* produto.h - uniao, intersecao, subtracao (itens 6, 7, 8). Dono: P4 */
#ifndef PRODUTO_H
#define PRODUTO_H
#include "automato.h"
/* Contrato: A e B precisam ser AFDs. O alfabeto do resultado e a uniao dos dois (cada AFD
 * e completado com estado morto). Devolvem 0 em sucesso e != 0 em erro: entrada nao-AFD,
 * mais de MAX_SIM simbolos no alfabeto comum ou mais de MAX_EST pares alcancaveis. */
int afd_uniao(const Automato *a, const Automato *b, Automato *o);
int afd_intersecao(const Automato *a, const Automato *b, Automato *o);
int afd_subtracao(const Automato *a, const Automato *b, Automato *o);
#endif
