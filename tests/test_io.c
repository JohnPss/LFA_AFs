/* Testes de src/io.c (issue #6): arquivos validos e um arquivo invalido por regra. */
#include <string.h>
#include "teste.h"
#include "io.h"

#define INV "tests/casos/invalidos/"
#define SAIDA_ERROS "bin/test_io_stderr.txt"

/* Arquivo invalido e a linha onde o erro deve ser apontado (0 = erro no fim do arquivo). */
static const struct { const char *arq; int linha; } INVALIDOS[] = {
    {INV "sem_alfabeto.txt", 1},        {INV "ordem_errada.txt", 3},
    {INV "simbolo_longo.txt", 1},       {INV "simbolo_lambda.txt", 1},
    {INV "simbolo_repetido.txt", 1},    {INV "muitos_simbolos.txt", 1},
    {INV "estado_repetido.txt", 2},     {INV "sem_estados.txt", 2},
    {INV "nome_longo.txt", 2},          {INV "muitos_estados.txt", 2},
    {INV "sem_inicial.txt", 3},         {INV "inicial_inexistente.txt", 3},
    {INV "final_inexistente.txt", 4},   {INV "lixo_apos_transicoes.txt", 5},
    {INV "origem_inexistente.txt", 6},  {INV "destino_inexistente.txt", 6},
    {INV "simbolo_fora.txt", 6},        {INV "transicao_incompleta.txt", 6},
    {INV "linha_longa.txt", 6},         {INV "sem_transicoes.txt", 0},
    {INV "vazio.txt", 0},               {INV "nao_existe.txt", 0},
};
#define N_INVALIDOS ((int)(sizeof INVALIDOS / sizeof INVALIDOS[0]))

static void testa_afn_exemplo(void) {
    Automato a;
    CHECA(auto_le("exemplos/afn_exemplo.txt", &a) == 0);
    CHECA(a.n_sim == 2 && a.alfa[0] == 'a' && a.alfa[1] == 'b');
    CHECA(a.n_est == 3 && strcmp(a.nome[2], "q2") == 0);
    CHECA(a.ini == CONJ_UNITARIO(0) && a.fin == CONJ_UNITARIO(2));
    CHECA(a.delta[0][0] == (CONJ_UNITARIO(0) | CONJ_UNITARIO(1)));   /* q0 a {q0,q1} */
    CHECA(a.delta[0][1] == CONJ_UNITARIO(0));
    CHECA(a.delta[1][1] == CONJ_UNITARIO(2));
    CHECA(a.delta[1][0] == CONJ_VAZIO && a.delta[0][LAMBDA] == CONJ_VAZIO);
}

static void testa_afnlambda_exemplo(void) {
    Automato a;
    CHECA(auto_le("exemplos/afnlambda_exemplo.txt", &a) == 0);
    CHECA(a.delta[0][LAMBDA] == CONJ_UNITARIO(1));                  /* q0 & q1 */
    CHECA(a.delta[1][1] == CONJ_UNITARIO(1));
}

/* CRLF, comentarios, tabs, varios iniciais, sem finais, repeticao, sem \n no fim. */
static void testa_formato_livre(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/formato_livre.txt", &a) == 0);
    CHECA(a.n_sim == 2 && a.n_est == 3);
    CHECA(a.ini == (CONJ_UNITARIO(0) | CONJ_UNITARIO(2)));
    CHECA(a.fin == CONJ_VAZIO);
    CHECA(a.delta[0][0] == (CONJ_UNITARIO(1) | CONJ_UNITARIO(2)));
    CHECA(a.delta[1][LAMBDA] == CONJ_UNITARIO(2));
    CHECA(a.delta[2][1] == CONJ_UNITARIO(0));                       /* ultima linha sem \n */
}

/* No limite: 64 estados, 16 simbolos, nomes de 31 caracteres, linhas de ~2100 caracteres. */
static void testa_limite(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/limite_64_estados.txt", &a) == 0);
    CHECA(a.n_est == MAX_EST && a.n_sim == MAX_SIM);
    CHECA(strlen(a.nome[63]) == TAM_NOME - 1);
    CHECA(a.delta[0][0] == conj_todos(MAX_EST));
    CHECA(a.fin == CONJ_UNITARIO(63));
}

/* Le o arquivo inteiro em buf (para procurar as mensagens de erro). */
static void le_tudo(const char *arq, char *buf, size_t tam) {
    FILE *f = fopen(arq, "r");
    size_t n = f ? fread(buf, 1, tam - 1, f) : 0;
    buf[n] = '\0';
    if (f) fclose(f);
}

/* Todo invalido retorna != 0 e a mensagem aponta "arquivo:linha:". */
static void testa_invalidos(void) {
    static char erros[16384];
    char esperado[128];
    Automato a;
    if (!freopen(SAIDA_ERROS, "w", stderr)) { CHECA(!"nao abriu " SAIDA_ERROS); return; }
    for (int i = 0; i < N_INVALIDOS; i++)
        CHECA(auto_le(INVALIDOS[i].arq, &a) != 0);
    fflush(stderr);
    le_tudo(SAIDA_ERROS, erros, sizeof erros);
    for (int i = 0; i < N_INVALIDOS; i++) {
        if (INVALIDOS[i].linha) sprintf(esperado, "%s:%d: ", INVALIDOS[i].arq, INVALIDOS[i].linha);
        else sprintf(esperado, "%s: ", INVALIDOS[i].arq);
        if (!strstr(erros, esperado)) printf("  faltou a mensagem \"%s...\"\n", esperado);
        CHECA(strstr(erros, esperado) != NULL);
    }
}

int main(void) {
    testa_afn_exemplo();
    testa_afnlambda_exemplo();
    testa_formato_livre();
    testa_limite();
    testa_invalidos();
    return FIM_TESTES();
}
