/* Testes de src/io.c: arquivos validos e invalidos em formato .txt e .json. */
#include <string.h>
#include "teste.h"
#include "io.h"
#include "simula.h"

#define INV "tests/casos/invalidos/"
#define SAIDA_ERROS "bin/test_io_stderr.txt"

static const struct { const char *arq; int linha; } INVALIDOS_TXT[] = {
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
    {INV "sem_finais.txt", 4},
};
#define N_INVALIDOS_TXT ((int)(sizeof INVALIDOS_TXT / sizeof INVALIDOS_TXT[0]))

static const char *INVALIDOS_JSON[] = {
    INV "simbolo_fora_alfabeto.json",
    INV "origem_inexistente.json",
    INV "destino_inexistente.json",
    INV "inicial_inexistente.json",
    INV "final_inexistente.json",
    INV "simbolo_invalido.json",
    INV "simbolo_repetido.json",
    INV "estado_repetido.json",
    INV "sem_inicial.json",
    INV "sem_estados.json",
    INV "chave_duplicada.json",
    INV "chave_desconhecida.json",
    INV "transicao_invalida_tamanho.json",
    INV "transicao_nome_longo.json",
    INV "token_muito_longo.json",
    INV "palavra_teste_longa.json",
    INV "muitas_palavras_teste.json",
    INV "palavras_teste_duplicada.json",
    INV "aceitas_duplicada.json",
    INV "rejeitadas_duplicada.json",
    INV "automato_repetido.json",
    INV "simbolo_espaco.json",
    INV "estado_invalido_espaco.json",
    INV "estado_invalido_hash.json",
    INV "json_malformado.json",
    INV "vazio.json",
    INV "sem_alfabeto.json",
    INV "sem_finais.json",
    INV "sem_transicoes.json",
};
#define N_INVALIDOS_JSON ((int)(sizeof INVALIDOS_JSON / sizeof INVALIDOS_JSON[0]))

static void testa_afn_exemplo(void) {
    Automato a;
    CHECA(auto_le("exemplos/afn_exemplo.txt", &a) == 0);
    CHECA(a.n_sim == 2 && a.alfa[0] == 'a' && a.alfa[1] == 'b');
    CHECA(a.n_est == 3 && strcmp(a.nome[2], "q2") == 0);
    CHECA(a.ini == CONJ_UNITARIO(0) && a.fin == CONJ_UNITARIO(2));
    CHECA(a.delta[0][0] == (CONJ_UNITARIO(0) | CONJ_UNITARIO(1)));
    CHECA(a.delta[0][1] == CONJ_UNITARIO(0));
    CHECA(a.delta[1][1] == CONJ_UNITARIO(2));
    CHECA(a.delta[1][0] == CONJ_VAZIO && a.delta[0][LAMBDA] == CONJ_VAZIO);
}

static void testa_afnlambda_exemplo(void) {
    Automato a;
    CHECA(auto_le("exemplos/afnlambda_exemplo.txt", &a) == 0);
    CHECA(a.delta[0][LAMBDA] == CONJ_UNITARIO(1));
    CHECA(a.delta[1][1] == CONJ_UNITARIO(1));
}

static void testa_formato_livre(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/formato_livre.txt", &a) == 0);
    CHECA(a.n_sim == 2 && a.n_est == 3);
    CHECA(a.ini == (CONJ_UNITARIO(0) | CONJ_UNITARIO(2)));
    CHECA(a.fin == CONJ_VAZIO);
    CHECA(a.delta[0][0] == (CONJ_UNITARIO(1) | CONJ_UNITARIO(2)));
    CHECA(a.delta[1][LAMBDA] == CONJ_UNITARIO(2));
    CHECA(a.delta[2][1] == CONJ_UNITARIO(0));
}

static void testa_limite(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/limite_64_estados.txt", &a) == 0);
    CHECA(a.n_est == MAX_EST && a.n_sim == MAX_SIM);
    CHECA(strlen(a.nome[63]) == TAM_NOME - 1);
    CHECA(a.delta[0][0] == conj_todos(MAX_EST));
    CHECA(a.fin == CONJ_UNITARIO(63));
}

static void le_tudo(const char *arq, char *buf, size_t tam) {
    FILE *f = fopen(arq, "r");
    size_t n = f ? fread(buf, 1, tam - 1, f) : 0;
    buf[n] = '\0';
    if (f) fclose(f);
}

static void testa_invalidos_txt(void) {
    static char erros[16384];
    char esperado[128];
    Automato a;
    if (!freopen(SAIDA_ERROS, "w", stderr)) { CHECA(0); return; }
    for (int i = 0; i < N_INVALIDOS_TXT; i++)
        CHECA(auto_le(INVALIDOS_TXT[i].arq, &a) != 0);
    fflush(stderr);
    le_tudo(SAIDA_ERROS, erros, sizeof erros);
    for (int i = 0; i < N_INVALIDOS_TXT; i++) {
        if (INVALIDOS_TXT[i].linha) sprintf(esperado, "%s:%d: ", INVALIDOS_TXT[i].arq, INVALIDOS_TXT[i].linha);
        else sprintf(esperado, "%s: ", INVALIDOS_TXT[i].arq);
        if (!strstr(erros, esperado)) printf("  faltou a mensagem \"%s...\"\n", esperado);
        CHECA(strstr(erros, esperado) != NULL);
    }
}

/* Exemplo do quadro: automato1 com transicoes, lambda e palavras-teste. */
static void testa_json_quadro(void) {
    Automato autos[4];
    char nomes[4][TAM_AUTO_NOME];
    PalavrasTeste pt[4];
    int n = 0;
    CHECA(auto_le_arquivo("exemplos/quadro_exemplo.json", autos, nomes, pt, 4, &n) == 0);
    CHECA(n == 1);
    CHECA(strcmp(nomes[0], "automato1") == 0);
    Automato *a = &autos[0];
    CHECA(a->n_est == 3 && a->n_sim == 2);
    CHECA(a->ini == CONJ_UNITARIO(0));
    CHECA(a->fin == CONJ_UNITARIO(2));
    CHECA(a->delta[0][0] == (CONJ_UNITARIO(0) | CONJ_UNITARIO(1)));
    CHECA(a->delta[0][1] == CONJ_UNITARIO(0));
    CHECA(a->delta[1][1] == CONJ_UNITARIO(2));
    CHECA(a->delta[1][LAMBDA] == CONJ_UNITARIO(2));

    CHECA(pt[0].n_aceitas == 2);
    CHECA(pt[0].n_rejeitadas == 2);
    CHECA(strcmp(pt[0].aceitas[0], "abab") == 0);
    CHECA(strcmp(pt[0].aceitas[1], "ab") == 0);
    CHECA(strcmp(pt[0].rejeitadas[0], "abb") == 0);
    CHECA(strcmp(pt[0].rejeitadas[1], "bbb") == 0);

    CHECA(aceita(a, "abab") == 1);
    CHECA(aceita(a, "ab") == 1);
    CHECA(aceita(a, "abb") == 0);
    CHECA(aceita(a, "bbb") == 0);
    CHECA(testa_palavras_automato(a, &pt[0]) == 0);
}

/* Chaves fora de ordem e conjuntos declarados com {} no lugar de []. */
static void testa_json_variacoes(void) {
    Automato a1, a2;
    CHECA(auto_le("tests/casos/validos/chaves_fora_de_ordem.json", &a1) == 0);
    CHECA(a1.n_est == 2 && a1.n_sim == 2);
    CHECA(a1.ini == CONJ_UNITARIO(0) && a1.fin == CONJ_UNITARIO(1));
    CHECA(aceita(&a1, "a") == 1 && aceita(&a1, "ab") == 1 && aceita(&a1, "b") == 0);

    CHECA(auto_le("tests/casos/validos/conjuntos_chaves.json", &a2) == 0);
    CHECA(a2.n_est == 2 && a2.n_sim == 2);
    CHECA(aceita(&a2, "0") == 1 && aceita(&a2, "01") == 1 && aceita(&a2, "1") == 0);
}

/* Multiplos automatos (via auto_le_arquivo e auto_le) e multiplos iniciais em JSON. */
static void testa_json_multiplos(void) {
    Automato autos[4], a_prim, a_var, a_ini;
    char nomes[4][TAM_AUTO_NOME];
    int n = 0;
    CHECA(auto_le_arquivo("tests/casos/validos/multiplos_automatos.json", autos, nomes, NULL, 4, &n) == 0);
    CHECA(n == 2);
    CHECA(strcmp(nomes[0], "primeiro") == 0);
    CHECA(strcmp(nomes[1], "segundo") == 0);
    CHECA(autos[0].n_est == 2 && autos[1].n_est == 1);

    CHECA(auto_le("tests/casos/validos/multiplos_automatos.json", &a_prim) == 0);
    CHECA(a_prim.n_est == 2 && strcmp(a_prim.nome[0], "p0") == 0);
    CHECA(auto_le("exemplos/varios_automatos.json", &a_var) == 0);
    CHECA(a_var.n_est == 3 && aceita(&a_var, "ab") == 1 && aceita(&a_var, "ba") == 0);

    CHECA(auto_le("tests/casos/validos/varios_iniciais.json", &a_ini) == 0);
    CHECA(conj_conta(a_ini.ini) == 2);
}

/* issue #23: arquivo com mais automatos do que cabe no buffer do chamador
 * avisa e nao estoura (multiplos_automatos.json tem 2, mas max=1 aqui). */
static void testa_json_limite_automatos(void) {
    static char erros[4096];
    Automato autos[1];
    char nomes[1][TAM_AUTO_NOME];
    int n = 0;
    if (!freopen(SAIDA_ERROS, "w", stderr)) { CHECA(0); return; }
    CHECA(auto_le_arquivo("tests/casos/validos/multiplos_automatos.json", autos, nomes, NULL, 1, &n) != 0);
    fflush(stderr);
    le_tudo(SAIDA_ERROS, erros, sizeof erros);
    CHECA(strstr(erros, "limite de automatos no arquivo excedido") != NULL);
}

/* issue #23: estado inicial sem nenhuma transicao de saida (so aceita
 * palavras que nao dependem dele sair do lugar) e transicao repetida no
 * arquivo (idempotente, nao e erro nem gera nao-determinismo). */
static void testa_casos_extremos_validos(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/inicial_sem_saidas.txt", &a) == 0);
    CHECA(!auto_e_completo(&a));
    CHECA(a.delta[auto_indice_estado(&a, "q0")][0] == CONJ_VAZIO);
    CHECA(a.delta[auto_indice_estado(&a, "q0")][1] == CONJ_VAZIO);
    CHECA(!aceita(&a, ""));
    CHECA(!aceita(&a, "a"));
    CHECA(!aceita(&a, "ab"));

    CHECA(auto_le("tests/casos/validos/transicao_repetida.txt", &a) == 0);
    CHECA(a.delta[auto_indice_estado(&a, "q0")][0] == CONJ_UNITARIO(auto_indice_estado(&a, "q1")));
    CHECA(aceita(&a, "a"));
    CHECA(!aceita(&a, "aa"));
}

/* Todos os JSON invalidos retornam != 0 com mensagem em stderr. */
static void testa_invalidos_json(void) {
    static char erros[16384];
    Automato a;
    if (!freopen(SAIDA_ERROS, "w", stderr)) { CHECA(0); return; }
    for (int i = 0; i < N_INVALIDOS_JSON; i++) {
        CHECA(auto_le(INVALIDOS_JSON[i], &a) != 0);
    }
    fflush(stderr);
    le_tudo(SAIDA_ERROS, erros, sizeof erros);
    for (int i = 0; i < N_INVALIDOS_JSON; i++) {
        char esperado[128];
        sprintf(esperado, "%s:", INVALIDOS_JSON[i]);
        if (!strstr(erros, esperado)) printf("  faltou erro para %s\n", esperado);
        CHECA(strstr(erros, esperado) != NULL);
    }
}

int main(void) {
    testa_afn_exemplo();
    testa_afnlambda_exemplo();
    testa_formato_livre();
    testa_limite();
    testa_invalidos_txt();
    testa_json_quadro();
    testa_json_variacoes();
    testa_json_multiplos();
    testa_json_limite_automatos();
    testa_casos_extremos_validos();
    testa_invalidos_json();
    return FIM_TESTES();
}
