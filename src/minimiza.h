/* minimiza.h - completar, minimizar, complemento. Dono: P3 */
#ifndef MINIMIZA_H
#define MINIMIZA_H
#include "automato.h"
int afd_completa(const Automato *in, Automato *out);
int afd_remove_inalcancaveis(const Automato *in, Automato *out);
int afd_minimiza(const Automato *in, Automato *out);     /* item 4 */
int afd_complemento(const Automato *in, Automato *out);  /* item 9 */
#endif
