/* Testes de src/io.c: arquivos .json validos e invalidos; outras extensoes sao recusadas. */
#include <string.h>
#include "teste.h"
#include "io.h"
#include "simula.h"
#include "equiv.h"

#define INV "tests/casos/invalidos/"
#define SAIDA_ERROS "bin/test_io_stderr.txt"

/* Automatos so entram por .json: qualquer outra extensao e recusada, mesmo se o arquivo existir. */
static const char *NAO_JSON[] = {
    "exemplos/palavras.txt",        /* existe, mas .txt so serve para listas de palavras */
    "exemplos/afn_exemplo.txt",     /* formato antigo, removido */
    "exemplos/afn_exemplo",         /* sem extensao */
    "exemplos/afn_exemplo.json.bak",
};
#define N_NAO_JSON ((int)(sizeof NAO_JSON / sizeof NAO_JSON[0]))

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
    INV "simbolo_lambda.json",
    INV "muitos_simbolos.json",
    INV "nome_longo.json",
    INV "muitos_estados.json",
    INV "nao_existe.json",
    INV "pt_raiz_sem_automato.json",
    INV "pt_raiz_duplicada.json",
    INV "iniciais_singular_e_plural.json",
    INV "descricao_nao_string.json",
    INV "descricao_duplicada.json",
    INV "simbolo_lambda_utf8.json",
};
#define N_INVALIDOS_JSON ((int)(sizeof INVALIDOS_JSON / sizeof INVALIDOS_JSON[0]))

static void testa_afn_exemplo(void) {
    Automato a;
    CHECA(auto_le("exemplos/afn_exemplo.json", &a) == 0);
    CHECA(a.n_sim == 2 && a.alfa[0] == 'a' && a.alfa[1] == 'b');
    CHECA(a.n_est == 3 && strcmp(a.nome[2], "q2") == 0);
    CHECA(conj_igual(a.ini, CONJ_UNITARIO(0)) && conj_igual(a.fin, CONJ_UNITARIO(2)));
    CHECA(conj_igual(a.delta[0][0], conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(1))));
    CHECA(conj_igual(a.delta[0][1], CONJ_UNITARIO(0)));
    CHECA(conj_igual(a.delta[1][1], CONJ_UNITARIO(2)));
    CHECA(conj_igual(a.delta[1][0], CONJ_VAZIO) && conj_igual(a.delta[0][LAMBDA], CONJ_VAZIO));
}

static void testa_afnlambda_exemplo(void) {
    Automato a;
    CHECA(auto_le("exemplos/afnlambda_exemplo.json", &a) == 0);
    CHECA(conj_igual(a.delta[0][LAMBDA], CONJ_UNITARIO(1)));
    CHECA(conj_igual(a.delta[1][1], CONJ_UNITARIO(1)));
}

/* 2 iniciais, nenhum final, transicao repetida e lambda. */
static void testa_sem_finais(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/finais_vazio.json", &a) == 0);
    CHECA(a.n_sim == 2 && a.n_est == 3);
    CHECA(conj_igual(a.ini, conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(2))));
    CHECA(conj_igual(a.fin, CONJ_VAZIO));
    CHECA(conj_igual(a.delta[0][0], conj_uniao(CONJ_UNITARIO(1), CONJ_UNITARIO(2))));
    CHECA(conj_igual(a.delta[1][LAMBDA], CONJ_UNITARIO(2)));
    CHECA(conj_igual(a.delta[2][1], CONJ_UNITARIO(0)));
}

static void testa_limite(void) {
    static Automato a;
    CHECA(auto_le("tests/casos/validos/limite_64_estados.json", &a) == 0);   /* limite antigo */
    CHECA(a.n_est == 64 && a.n_sim == 16);
    CHECA(strlen(a.nome[63]) == TAM_NOME - 1);
    CHECA(conj_igual(a.delta[0][0], conj_todos(64)));
    CHECA(conj_igual(a.fin, CONJ_UNITARIO(63)));
    /* limite atual: 256 estados de 31 caracteres e 32 simbolos (257 e 33 estao em invalidos/) */
    CHECA(auto_le("tests/casos/validos/limite_256_estados.json", &a) == 0);
    CHECA(a.n_est == MAX_EST && a.n_sim == MAX_SIM && MAX_EST == 256 && MAX_SIM == 32);
    CHECA(strlen(a.nome[MAX_EST - 1]) == TAM_NOME - 1);
    CHECA(conj_igual(a.delta[0][0], conj_todos(MAX_EST)));
    CHECA(conj_igual(a.fin, CONJ_UNITARIO(MAX_EST - 1)));
    CHECA(conj_igual(a.delta[MAX_EST - 1][1], CONJ_UNITARIO(0)));
    CHECA(aceita(&a, "a") && aceita(&a, "ab") && !aceita(&a, "") && !aceita(&a, "b"));
}

static void le_tudo(const char *arq, char *buf, size_t tam) {
    FILE *f = fopen(arq, "r");
    size_t n = f ? fread(buf, 1, tam - 1, f) : 0;
    buf[n] = '\0';
    if (f) fclose(f);
}

/* Arquivos que nao sao .json: auto_le e auto_le_arquivo recusam com mensagem. */
static void testa_nao_json(void) {
    static char erros[16384];
    Automato a, lista[2];
    char esperado[160];
    int n = 0;
    if (!freopen(SAIDA_ERROS, "w", stderr)) { CHECA(0); return; }
    for (int i = 0; i < N_NAO_JSON; i++) {
        CHECA(auto_le(NAO_JSON[i], &a) != 0);
        CHECA(auto_le_arquivo(NAO_JSON[i], lista, NULL, NULL, 2, &n) != 0);
    }
    fflush(stderr);
    le_tudo(SAIDA_ERROS, erros, sizeof erros);
    for (int i = 0; i < N_NAO_JSON; i++) {
        sprintf(esperado, "%s: formato não suportado", NAO_JSON[i]);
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
    CHECA(conj_igual(a->ini, CONJ_UNITARIO(0)));
    CHECA(conj_igual(a->fin, CONJ_UNITARIO(2)));
    CHECA(conj_igual(a->delta[0][0], conj_uniao(CONJ_UNITARIO(0), CONJ_UNITARIO(1))));
    CHECA(conj_igual(a->delta[0][1], CONJ_UNITARIO(0)));
    CHECA(conj_igual(a->delta[1][1], CONJ_UNITARIO(2)));
    CHECA(conj_igual(a->delta[1][LAMBDA], CONJ_UNITARIO(2)));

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
    CHECA(conj_igual(a1.ini, CONJ_UNITARIO(0)) && conj_igual(a1.fin, CONJ_UNITARIO(1)));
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
    CHECA(strstr(erros, "o arquivo tem mais autômatos do que o espaço livre em memória (1 vaga)") != NULL);
}

/* issue #23: estado inicial sem nenhuma transicao de saida (so aceita
 * palavras que nao dependem dele sair do lugar) e transicao repetida no
 * arquivo (idempotente, nao e erro nem gera nao-determinismo). */
static void testa_casos_extremos_validos(void) {
    Automato a;
    CHECA(auto_le("tests/casos/validos/inicial_sem_saidas.json", &a) == 0);
    CHECA(!auto_e_completo(&a));
    CHECA(conj_igual(a.delta[auto_indice_estado(&a, "q0")][0], CONJ_VAZIO));
    CHECA(conj_igual(a.delta[auto_indice_estado(&a, "q0")][1], CONJ_VAZIO));
    CHECA(!aceita(&a, ""));
    CHECA(!aceita(&a, "a"));
    CHECA(!aceita(&a, "ab"));

    CHECA(auto_le("tests/casos/validos/transicao_repetida.json", &a) == 0);
    CHECA(conj_igual(a.delta[auto_indice_estado(&a, "q0")][0], CONJ_UNITARIO(auto_indice_estado(&a, "q1"))));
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

/* Variacoes do formato do professor/colega: "palavras-teste" na raiz (vale para o automato
 * anterior), "descricao", "estado-inicial" singular e lambda escrita como "λ" ou "ε". */
static void testa_json_variacoes_formato(void) {
    static Automato autos[4], q;
    static char nomes[4][TAM_AUTO_NOME];
    static PalavrasTeste pt[4];
    int n = 0;

    /* foto do quadro: palavras-teste fora do objeto do automato */
    CHECA(auto_le_arquivo("exemplos/quadro_professor.json", autos, nomes, pt, 4, &n) == 0);
    CHECA(n == 2 && strcmp(nomes[0], "automato1") == 0 && strcmp(nomes[1], "automato2") == 0);
    CHECA(pt[0].n_aceitas == 2 && strcmp(pt[0].aceitas[0], "abab") == 0 && strcmp(pt[0].aceitas[1], "ab") == 0);
    CHECA(pt[0].n_rejeitadas == 2 && strcmp(pt[0].rejeitadas[1], "bbb") == 0);
    CHECA(pt[1].n_aceitas == 3 && strcmp(pt[1].aceitas[0], "1") == 0);
    CHECA(pt[1].n_rejeitadas == 3 && pt[1].rejeitadas[0][0] == '\0');
    CHECA(testa_palavras_automato(&autos[0], &pt[0]) == 0);
    CHECA(testa_palavras_automato(&autos[1], &pt[1]) == 0);
    CHECA(autos[0].desc[0] == '\0');
    CHECA(auto_le("exemplos/quadro_exemplo.json", &q) == 0);   /* mesmo automato, palavras dentro */
    CHECA(equivalentes(&q, &autos[0], 8, NULL) == 1);
    CHECA(auto_le("exemplos/quadro_professor.json", &q) == 0);  /* sem vetor de testes: descarta */
    CHECA(q.n_est == 3);

    /* descricao (com aspas escapadas e UTF-8) */
    CHECA(auto_le_arquivo("exemplos/com_descricao.json", autos, nomes, pt, 4, &n) == 0 && n == 2);
    CHECA(strcmp(autos[0].desc, "Palavras que terminam com b") == 0);
    CHECA(strcmp(autos[1].desc, "Come\xC3\xA7" "a e termina com \"a\" \xE2\x80\x94 AFN cujo AFD tem estado \xE2\x88\x85") == 0);

    /* estado-inicial singular; lambda como "λ" (automato1), "ε" e "&" (automato2) */
    CHECA(auto_le_arquivo("exemplos/estado_inicial_singular.json", autos, nomes, pt, 4, &n) == 0 && n == 2);
    CHECA(conj_igual(autos[0].ini, CONJ_UNITARIO(0)) && conj_igual(autos[0].delta[0][LAMBDA], CONJ_UNITARIO(1)));
    CHECA(conj_igual(autos[1].ini, CONJ_UNITARIO(0)));
    CHECA(conj_igual(autos[1].delta[0][LAMBDA], CONJ_UNITARIO(1)));   /* s -ε-> t */
    CHECA(conj_igual(autos[1].delta[2][LAMBDA], CONJ_UNITARIO(0)));   /* u -&-> s */
    CHECA(pt[0].n_aceitas == 4 && pt[1].n_aceitas == 3);              /* dentro e na raiz */
    CHECA(aceita(&autos[0], "") && aceita(&autos[0], "aabb") && !aceita(&autos[0], "ba"));
    CHECA(aceita(&autos[1], "0101") && !aceita(&autos[1], "10"));
}

/* Mensagens claras para os erros das variacoes de formato. */
static void testa_mensagens_variacoes(void) {
    static char erros[8192];
    static const char *CASOS[][2] = {
        {INV "pt_raiz_sem_automato.json", ":2: 'palavras-teste' fora de um autômato precisa vir logo depois dele"},
        {INV "pt_raiz_duplicada.json", ":7: palavras-teste repetidas para o autômato 'automato1'"},
        {INV "iniciais_singular_e_plural.json", "use 'estados-iniciais' ou 'estado-inicial', não os dois"},
        {INV "descricao_nao_string.json", "'descricao' deve ser uma string"},
        {INV "descricao_duplicada.json", "chave repetida 'descricao'"},
        {INV "simbolo_lambda_utf8.json", "'&', '\xCE\xBB' e '\xCE\xB5' são reservados para lambda"},
        {INV "muitos_estados.json", "mais de 256 estados"},
        {INV "muitos_simbolos.json", "mais de 32 símbolos"},
    };
    static Automato a;
    int n = (int)(sizeof CASOS / sizeof CASOS[0]);
    if (!freopen(SAIDA_ERROS, "w", stderr)) { CHECA(0); return; }
    for (int i = 0; i < n; i++) CHECA(auto_le(CASOS[i][0], &a) != 0);
    fflush(stderr);
    le_tudo(SAIDA_ERROS, erros, sizeof erros);
    for (int i = 0; i < n; i++) {
        if (!strstr(erros, CASOS[i][1])) printf("  faltou a mensagem \"%s\" (%s)\n", CASOS[i][1], CASOS[i][0]);
        CHECA(strstr(erros, CASOS[i][1]) != NULL);
    }
}

int main(void) {
    testa_afn_exemplo();
    testa_afnlambda_exemplo();
    testa_sem_finais();
    testa_limite();
    testa_nao_json();
    testa_json_quadro();
    testa_json_variacoes();
    testa_json_multiplos();
    testa_json_limite_automatos();
    testa_casos_extremos_validos();
    testa_invalidos_json();
    testa_json_variacoes_formato();
    testa_mensagens_variacoes();
    return FIM_TESTES();
}
