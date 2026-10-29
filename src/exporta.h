/* exporta.h - exportacao de automatos (.txt, .dot, .jff, .json). Dono: P1 */
#ifndef EXPORTA_H
#define EXPORTA_H

#include "automato.h"
#include "io.h"

int auto_salva_txt(const Automato *a, const char *arq);  /* formato legado */
int auto_salva_dot(const Automato *a, const char *arq);  /* Graphviz */
int auto_salva_jff(const Automato *a, const char *arq);  /* JFLAP */
int auto_salva_json(const Automato *a, const char *arq); /* formato JSON do professor */
int auto_salva_json_com_testes(const Automato *a, const char *arq,
                               const char *nome, const PalavrasTeste *testes);

#endif
