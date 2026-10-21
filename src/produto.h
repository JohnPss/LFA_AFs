/* produto.h - uniao, intersecao, subtracao (itens 6, 7, 8). Dono: P4 */
#ifndef PRODUTO_H
#define PRODUTO_H
#include "automato.h"
int afd_uniao(const Automato *a, const Automato *b, Automato *o);
int afd_intersecao(const Automato *a, const Automato *b, Automato *o);
int afd_subtracao(const Automato *a, const Automato *b, Automato *o);
#endif
