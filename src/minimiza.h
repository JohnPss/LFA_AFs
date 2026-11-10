/* minimiza.h - completar, minimizar, complemento. Dono: P3 */
#ifndef MINIMIZA_H
#define MINIMIZA_H
#include "automato.h"
/* Contrato: devolvem 0 em sucesso e != 0 em erro (mensagem em stderr). A entrada precisa
 * ser AFD (um inicial, sem lambda, no maximo 1 destino por simbolo): senao e erro, e o
 * AFN deve ser convertido antes pelo item 3. `in` nao e alterado; `out` so vale se retornar 0. */
int afd_completa(const Automato *in, Automato *out);
int afd_remove_inalcancaveis(const Automato *in, Automato *out);
int afd_minimiza(const Automato *in, Automato *out);     /* item 4 */
int afd_complemento(const Automato *in, Automato *out);  /* item 9 */
#endif
