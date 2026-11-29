/* exporta.h - exportacao de automatos (.json, .dot, .jff). Dono: P1 */
#ifndef EXPORTA_H
#define EXPORTA_H

#include "automato.h"
#include "io.h"

/* Contrato: devolvem 0 em sucesso e != 0 se nao der para criar o arquivo ou, no .jff, se houver
 * varios iniciais (mensagem em stderr). A descricao (Automato.desc) vai como "descricao" no .json,
 * titulo (label) no .dot e comentario XML no .jff.
 * .json pode ser relido por auto_le sem perda; .dot e .jff sao so para visualizar. */
int auto_salva_dot(const Automato *a, const char *arq);  /* Graphviz */
int auto_salva_jff(const Automato *a, const char *arq);  /* JFLAP */
int auto_salva_json(const Automato *a, const char *arq); /* formato JSON do professor */
int auto_salva_json_com_testes(const Automato *a, const char *arq,
                               const char *nome, const PalavrasTeste *testes);

#endif
