/* equiv.h - oraculo de equivalencia e propriedades por forca bruta (issue #21). Dono: P3 */
#ifndef EQUIV_H
#define EQUIV_H

#include "automato.h"
#include "io.h"

#define EQUIV_TAM_PADRAO   8
#define EQUIV_MAX_PALAVRAS 5000000ULL   /* aborta se |Sigma|^N > 5 milhoes */
#define EQUIV_MAX_ALFA     (3 * MAX_SIM)

/* Predicado sobre os resultados de aceita(a, w) e aceita(b, w). */
typedef int (*PredicadoEquiv)(int r_a, int r_b);

/* Todas as funcoes abaixo retornam:
 *   1 se a propriedade vale para todas as palavras de tamanho 0..tam_max;
 *   0 se encontrar contraexemplo (copiado para contraexemplo, se != NULL);
 *  -1 se os argumentos forem invalidos ou |Sigma|^tam_max > EQUIV_MAX_PALAVRAS. */
int propriedade(const Automato *a, const Automato *b, const Automato *res,
                PredicadoEquiv pred, int tam_max, char *contraexemplo);
int equivalentes(const Automato *a, const Automato *b, int tam_max, char *contraexemplo);
int propriedade_complemento(const Automato *orig, const Automato *comp,
                            int tam_max, char *contraexemplo);
int propriedade_uniao(const Automato *a, const Automato *b, const Automato *u,
                      int tam_max, char *contraexemplo);
int propriedade_intersecao(const Automato *a, const Automato *b, const Automato *inter,
                           int tam_max, char *contraexemplo);
int propriedade_subtracao(const Automato *a, const Automato *b, const Automato *sub,
                          int tam_max, char *contraexemplo);

/* Validacao cruzada com as palavras-teste declaradas no JSON. */
int valida_palavras_teste(const Automato *a, const PalavrasTeste *t, char *contraexemplo);
int equivalentes_com_testes(const Automato *a, const PalavrasTeste *ta,
                            const Automato *b, const PalavrasTeste *tb,
                            int tam_max, char *contraexemplo);

#endif
