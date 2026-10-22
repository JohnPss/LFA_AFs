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

Conj fecho_lambda(const Automato *a, Conj s){
    /* Calula todos os estados alcançaveis por lambda a partir do cojunto s
    usando apenas transiçoes lambda 
    */
    Conj fecho = s;
    int pilha[MAX_EST];
    int topo = 0;

    /* Coloca na pilha todos os estados que ja estão em s
    */
    for (int q = 0; q<a ->n_est; q++ ){
        if (CONJ_TEM(s,q)){
            pilha[topo++] = q;
        }
    }
    // Enquanto tiver estados para serem explorados na pilha
    while (topo >0){
        int u = pilha[--topo]; // retira o ultimo estado adicionado na pilha
        Conj destinos = a->delta[u][LAMBDA]; // Consulta os estinos alcançaveis por lambda a partir de u
        
        // Itera sobre cada possível estado do  v
        for (int v = 0; v < a->n_est; v++ ){
            // se v nao estiver em fecho e for um destino alcançavel por lambda 
            if(CONJ_TEM(destinos, v)&& !CONJ_TEM(fecho, v)){
                fecho |= CONJ_UNITARIO(v); // adiciona v em fecho
                pilha[topo++] = v; // adiciona v na pilha para ser explorado
            }
            
        }

    }
    // Retorna o fecho por lambda de s
    return fecho; 
    
}

/* Funcao que converte um AFN-lambda em um AFN, removendo as transicoes lambda */
int  afnlambda_para_afn(const Automato *in, Automato *out) {
    /* delta(q,a) - fecho(delta(fecho(q),a))
    q vira final se o seu fecho contem algum estado final original
    depois zera a coluna delta 
    */

    if(!in || !out) return -1;

    // Variavel auxiliar para caso in e out apontem para o mesmo automato
    Automato res;
    auto_copia(in, &res);

    // Recalcula estados finais, e q vira final se o seu fecho contem algum estado final original
    res.fin = CONJ_VAZIO;
    for (int q = 0; q< in->n_est; q++){
        Conj fecho_q = fecho_lambda(in, CONJ_UNITARIO(q));
        if ((fecho_q & in->fin) != CONJ_VAZIO){
            res.fin |= CONJ_UNITARIO(q);
        }
    }   

    // Recalcula transições para estado q e estado s
    for (int q=0; q< in->n_est;q++){
        Conj fecho_q = fecho_lambda(in, CONJ_UNITARIO(q));
        
        for (int s= 0; s< in->n_sim;s++){
            Conj destino_simbolo = CONJ_VAZIO;

            // Verifica e enontra todos os destinos lendo s a partir do fecho de q
            for (int u =0; u < in->n_est; u++){
                if(CONJ_TEM(fecho_q, u)){
                    destino_simbolo |= in -> delta[u][s];
                }
            }

            // Aplica fecho lambda sobre os destinos encontrados
            res.delta[q][s] = fecho_lambda(in, destino_simbolo);

        }
        // Zera as transicoes lambda para este estado
        res.delta[q][LAMBDA] = CONJ_VAZIO;
    }
    
    *out = res;
    return 0;


 }
int  afn_para_afd(const Automato *in, Automato *out) { (void)in; (void)out; return -1; }
