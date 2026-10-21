/* exporta.h - exportacao de autômatos. Dono: P1 */
#ifndef EXPORTA_H
#define EXPORTA_H
#include "automato.h"
int auto_salva_txt(const Automato *a, const char *arq);  /* mesmo formato lido por auto_le */
int auto_salva_dot(const Automato *a, const char *arq);  /* Graphviz */
int auto_salva_jff(const Automato *a, const char *arq);  /* JFLAP */
#endif
