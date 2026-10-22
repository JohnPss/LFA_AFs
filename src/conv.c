/* conv.c - conversoes entre tipos de automato.
 * Item 1 (P1): multi_ini_para_afnlambda.
 * Itens 2 e 3 (P2): fecho_lambda, afnlambda_para_afn, afn_para_afd. */
#include <stdio.h>
#include <string.h>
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

static int busca_subconjuntos(const Conj subconjuntos[], int n, Conj target){
    for ( int i = 0; i< n ; i++){
        if(subconjuntos[i]== target) {
            return i;
        }
    }
    return -1;
}



static void formata_nome_subconjuntos(const Automato *automato, Conj estados_ativos,
    char *nome_saida, size_t capacidade_saida ){
    if(estados_ativos== CONJ_VAZIO){
        snprintf(nome_saida, capacidade_saida, "\xE2\x88\x85");
        // o caractere UTF-8 "∅" (\xE2\x88\x85
        return;
    }
    

    nome_saida[0]='{';
    nome_saida[1]='\0';
    int primeiro_elemento = 1;

    for (int estado = 0; estado < automato->n_est; estado++){
        if(!CONJ_TEM(estados_ativos, estado)){
            continue;
        }
        if (!primeiro_elemento){
            strncat(nome_saida,",", capacidade_saida - strlen(nome_saida)-1);
        }
        strncat(nome_saida, automato->nome[estado], capacidade_saida - strlen(nome_saida)-1);
        primeiro_elemento = 0;
    }
    strncat(nome_saida, "}", capacidade_saida - strlen(nome_saida)-1);
}



int afn_para_afd(const Automato *entrada, Automato *saida) {
    // Verificando se os ponteiros sao validos
    if (!entrada || !saida) return -1;
    
    // Variavel local, para evitar sobreposiçao de dados
    Automato resultado;
    auto_zera(&resultado); // zerando resultados
    resultado.n_sim = entrada->n_sim; // Numero de simbolos
    memcpy(resultado.alfa, entrada->alfa, entrada->n_sim); // copiando alfabeto
    
    // Vetor para associar cada subconjunto de estados do AFN com um unico estado do AFD
    Conj subconjuntos[MAX_EST];
    int total_subconjuntos = 0;
    // Estado inicial do AFD
    Conj fecho_inicial = fecho_lambda(entrada, entrada->ini); // Fecho por lambda do estado inicial do AFN
    subconjuntos[0] = fecho_inicial;
    formata_nome_subconjuntos(entrada, fecho_inicial, resultado.nome[0], TAM_NOME);
    resultado.ini = CONJ_UNITARIO(0);
    resultado.n_est = 1;
    total_subconjuntos = 1;
    // Verificando um estado final
    // Um estado AFD é final, se qualquer um dos estados do AFN contidos nele for final
    /* A interseção de conjuntos em operações de bit mask são feitadas usando operadro AND.
    Se a intersecção for diferente de vazio então siggnifica que existe pelo menos um estado final
    */ 
    if ((fecho_inicial & entrada->fin) != CONJ_VAZIO) {
        resultado.fin |= CONJ_UNITARIO(0);
    }
    // Usando BFS para garatir que todos os estados descobertos 
    // sejam explorados até que o automato fique completo
    int atual = 0;
    while (atual < total_subconjuntos) {
        Conj grupo_atual = subconjuntos[atual];
        for (int s = 0; s < entrada->n_sim; s++) {
            Conj destinos = CONJ_VAZIO;
            for (int u = 0; u < entrada->n_est; u++) {
                if (CONJ_TEM(grupo_atual, u)) {
                    destinos |= entrada->delta[u][s];
                }
            }
            destinos = fecho_lambda(entrada, destinos);
            int idx_destino = busca_subconjuntos(subconjuntos, total_subconjuntos, destinos);
            
            // Cadastra novo estado apenas se ainda nao foi descoberto
            if (idx_destino == -1) {
                if (total_subconjuntos >= MAX_EST) return -1;
                idx_destino = total_subconjuntos;
                subconjuntos[idx_destino] = destinos;
                formata_nome_subconjuntos(entrada, destinos, resultado.nome[idx_destino], TAM_NOME);
                total_subconjuntos++;
                resultado.n_est = total_subconjuntos;
                if ((destinos & entrada->fin) != CONJ_VAZIO) {
                    resultado.fin |= CONJ_UNITARIO(idx_destino);
                }
            }
            resultado.delta[atual][s] = CONJ_UNITARIO(idx_destino);
        }
        atual++; // Avanca para o proximo estado da fila BFS
    }
    *saida = resultado;
    return 0;
}

