/* conv.c - conversoes entre tipos de automato.
 * Item 1 (P1): multi_ini_para_afnlambda.
 * Itens 2 e 3 (P2): fecho_lambda, afnlambda_para_afn, afn_para_afd. */
#include <stdio.h>
#include "conv.h"

/* Item 1: AFN com varios estados iniciais -> AFN-lambda com um unico inicial.
 * Cria um estado novo "qi" com transicao lambda para cada inicial antigo.
 * Sem consumir simbolo, de qi o automato pode ir para qualquer inicial
 * antigo, entao a linguagem nao muda. Os finais continuam os mesmos: se um
 * inicial antigo for final, a palavra vazia segue aceita pelo fecho-lambda. */
int multi_ini_para_afnlambda(const Automato *in, Automato *out) {
    char nome[TAM_NOME];
    int qi;
    auto_copia(in, out);
    if (conj_conta(in->ini) <= 1) return 0;            /* ja tem um unico inicial */
    auto_nome_unico(out, "qi", nome);
    if ((qi = auto_adiciona_estado(out, nome)) < 0) {
        fprintf(stderr, "item 1: ja ha %d estados, nao cabe o novo estado inicial\n", MAX_EST);
        return 1;
    }
    out->delta[qi][LAMBDA] = in->ini;                  /* qi -&-> cada inicial antigo */
    out->ini = CONJ_UNITARIO(qi);
    return 0;
}

/* TODO: issues #8, #9 (item 2), #10 (item 3) */
Conj fecho_lambda(const Automato *a, Conj s) { (void)a; return s; }
int  afnlambda_para_afn(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }
int  afn_para_afd(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }
