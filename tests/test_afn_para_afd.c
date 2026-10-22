#include <string.h>
#include "teste.h"
#include "automato.h"
#include "io.h"
#include "conv.h"

static void testa_conversao_afn_exemplo(void){
    Automato entrada, saida;
    CHECA(auto_le("exemplos/afn_exemplo.txt", &entrada)==0);
    CHECA(afn_para_afd(&entrada, &saida)==0);
    CHECA(saida.n_est==3);
    
    for (int q= 0; q<saida.n_est;q++){
        for (int s =0; s<saida.n_sim;s++){
            CHECA(conj_conta(saida.delta[q][s])==1);
        }
    }

    CHECA(saida.ini == CONJ_UNITARIO(0));
    CHECA(CONJ_TEM(saida.fin,2));
    

}


static void testa_estado_morto(void){
    Automato entrada, saida;
    entrada.n_sim =2; entrada.alfa[0]='a'; entrada.alfa[1]='b'; 
    entrada.n_est = 2; 
    auto_adiciona_estado(&entrada, "q0");
    auto_adiciona_estado(&entrada, "q1");
    entrada.ini = CONJ_UNITARIO(0);
    entrada.fin = CONJ_UNITARIO(1) ;   

    entrada.delta[0][0] = CONJ_UNITARIO(1);
    CHECA(afn_para_afd(&entrada, &saida)==0);

    int achou_morto = 0;
    for (int q=0; q< saida.n_est; q++){
        if(strcmp(saida.nome[q],"\xE2\x88\x85") == 0 ) achou_morto =1;

    }
    CHECA(achou_morto==1);
    
}



int main(void) {
    testa_conversao_afn_exemplo();
    testa_estado_morto();
    return FIM_TESTES();

}