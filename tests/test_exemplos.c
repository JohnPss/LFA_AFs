/* Gabaritos manuais da issue #20, independentes da saida do programa. */
#include <stdio.h>
#include <string.h>
#include "teste.h"
#include "io.h"
#include "minimiza.h"
#include "simula.h"

#define MAX_EXEMPLOS 16

static Automato autos[MAX_EXEMPLOS];
static char nomes[MAX_EXEMPLOS][TAM_AUTO_NOME];
static PalavrasTeste testes[MAX_EXEMPLOS];

static const char *arquivos[] = {
    "exemplos/afn_exemplo.json", "exemplos/afn_contem_aba.json",
    "exemplos/afnlambda_exemplo.json", "exemplos/afnlambda_cadeia.json",
    "exemplos/afnlambda_ciclo.json", "exemplos/multi_inicial.json",
    "exemplos/multi_inicial_01.json", "exemplos/afd_par_a.json",
    "exemplos/afd_incompleto.json", "exemplos/afd_nao_minimo.json",
    "exemplos/complemento_incompleto.json", "exemplos/min_6estados.json",
    "exemplos/min_hopcroft.json", "exemplos/op_a.json", "exemplos/op_b.json",
    "exemplos/op_c.json", "exemplos/conjuntos_chaves.json",
    "exemplos/quadro_exemplo.json", "exemplos/varios_automatos.json",
    "exemplos/catalogo.json", "exemplos/operacoes.json",
    "exemplos/quadro_professor.json", "exemplos/com_descricao.json",
    "exemplos/estado_inicial_singular.json", "exemplos/grande_100_estados.json"
};

/* Cada exemplo tem um gabarito homonimo em tests/casos/esperados/. */
static FILE *abre_gabarito(const char *arquivo) {
    const char *base = strrchr(arquivo, '/');
    const char *ext;
    char caminho[256];
    base = base ? base + 1 : arquivo;
    ext = strrchr(base, '.');
    CHECA(ext != NULL);
    if (!ext) return NULL;
    snprintf(caminho, sizeof caminho, "tests/casos/esperados/%.*s.esperado",
             (int)(ext - base), base);
    FILE *f = fopen(caminho, "r");
    if (!f) printf("Gabarito ausente: %s\n", caminho);
    CHECA(f != NULL);
    return f;
}

/* Ignora comentarios e linhas vazias nos gabaritos escritos a mao. */
static int linha_util(FILE *f, char linha[256]) {
    while (fgets(linha, 256, f)) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] && linha[0] != '#') return 1;
    }
    return 0;
}

static int indice_auto(const char *nome, int n) {
    if (strcmp(nome, "-") == 0) return n == 1 ? 0 : -1;
    for (int i = 0; i < n; i++)
        if (strcmp(nome, nomes[i]) == 0) return i;
    return -1;
}

/* Compara uma palavra do gabarito com a linguagem declarada. */
static void confere_caso(const Automato *a, const char *arq, const char *linha) {
    char esperado[16], palavra[128], sobra[2];
    int campos = sscanf(linha, "%15s %127s %1s", esperado, palavra, sobra);
    CHECA(campos == 2);
    if (campos != 2) return;
    CHECA(strcmp(esperado, "ACEITA") == 0 || strcmp(esperado, "REJEITADA") == 0);
    const char *entrada = strcmp(palavra, "<epsilon>") == 0 ? "" : palavra;
    int obtido = aceita(a, entrada), correto = strcmp(esperado, "ACEITA") == 0;
    if (obtido != correto)
        printf("Gabarito divergente: %s, palavra '%s', esperado %s\n", arq, entrada, esperado);
    CHECA(obtido == correto);
}

/* As palavras-teste do JSON tambem precisam concordar com a linguagem. */
static void confere_json(const Automato *a, const PalavrasTeste *t) {
    for (int i = 0; i < t->n_aceitas; i++) CHECA(aceita(a, t->aceitas[i]) == 1);
    for (int i = 0; i < t->n_rejeitadas; i++) CHECA(aceita(a, t->rejeitadas[i]) == 0);
}

/* Valida todos os automatos de um arquivo e exige uma secao por automato. */
static void valida_exemplo(const char *arq) {
    int n = 0, atual = -1, casos = 0, vistos[MAX_EXEMPLOS] = {0};
    char linha[256], nome[64], sobra[2];
    int r = auto_le_arquivo(arq, autos, nomes, testes, MAX_EXEMPLOS, &n);
    CHECA(r == 0);
    if (r != 0 || n < 1) return;
    FILE *g = abre_gabarito(arq);
    if (!g) return;
    while (linha_util(g, linha)) {
        if (linha[0] == '@') {
            if (sscanf(linha, "@ %63s %1s", nome, sobra) != 1) {
                CHECA(0);
                continue;
            }
            atual = indice_auto(nome, n);
            CHECA(atual >= 0);
            if (atual >= 0) vistos[atual] = 1;
        } else if (atual >= 0) {
            confere_caso(&autos[atual], arq, linha);
            casos++;
        } else CHECA(atual >= 0);
    }
    CHECA(fclose(g) == 0);
    CHECA(casos > 0);
    for (int i = 0; i < n; i++) {
        CHECA(vistos[i]);
        confere_json(&autos[i], &testes[i]);
    }
}

/* A notacao a{1100} no gabarito representa a linha longa, sem duplica-la. */
static int palavra_esperada(const char *marcador, const char *palavra) {
    if (strcmp(marcador, "<epsilon>") == 0) return palavra[0] == '\0';
    if (strcmp(marcador, "a{1100}") != 0) return strcmp(marcador, palavra) == 0;
    if (strlen(palavra) != 1100) return 0;
    for (int i = 0; i < 1100; i++) if (palavra[i] != 'a') return 0;
    return 1;
}

/* Confere arquivo de palavras linha por linha contra seu gabarito manual. */
static void valida_palavras(const char *arq) {
    char linha[256], palavra[2048], esperado[16], marcador[128], sobra[2], auto_arq[128];
    FILE *g = abre_gabarito(arq), *p;
    Automato a;
    if (!g) return;
    if (!linha_util(g, linha) || sscanf(linha, "@ %127s %1s", auto_arq, sobra) != 1) {
        CHECA(0);
        fclose(g);
        return;
    }
    if (auto_le(auto_arq, &a) != 0) { CHECA(0); fclose(g); return; }
    p = fopen(arq, "r");
    CHECA(p != NULL);
    if (!p) { fclose(g); return; }
    while (linha_util(g, linha)) {
        if (sscanf(linha, "%15s %127s %1s", esperado, marcador, sobra) != 2 ||
            !fgets(palavra, sizeof palavra, p)) { CHECA(0); break; }
        CHECA(strcmp(esperado, "ACEITA") == 0 || strcmp(esperado, "REJEITADA") == 0);
        palavra[strcspn(palavra, "\r\n")] = '\0';
        CHECA(palavra_esperada(marcador, palavra));
        CHECA(aceita(&a, palavra) == (strcmp(esperado, "ACEITA") == 0));
    }
    CHECA(fgets(palavra, sizeof palavra, p) == NULL);
    CHECA(fclose(p) == 0);
    CHECA(fclose(g) == 0);
}

/* Prova que os exemplos representam as categorias prometidas no README. */
static void valida_categorias(void) {
    Automato a, reduzido;
    CHECA(auto_le("exemplos/afn_contem_aba.json", &a) == 0);
    CHECA(!auto_e_afd(&a) && conj_conta(a.delta[0][0]) == 2);
    CHECA(auto_le("exemplos/afnlambda_ciclo.json", &a) == 0);
    CHECA(!auto_e_afd(&a) && CONJ_TEM(a.delta[0][LAMBDA], 1));
    CHECA(CONJ_TEM(a.delta[1][LAMBDA], 0));
    CHECA(auto_le("exemplos/multi_inicial_01.json", &a) == 0);
    CHECA(conj_conta(a.ini) == 2);
    CHECA(auto_le("exemplos/afd_par_a.json", &a) == 0);
    CHECA(auto_e_afd(&a) && auto_e_completo(&a));
    CHECA(auto_le("exemplos/afd_incompleto.json", &a) == 0);
    CHECA(auto_e_afd(&a) && !auto_e_completo(&a));
    CHECA(auto_le("exemplos/afd_nao_minimo.json", &a) == 0);
    CHECA(auto_e_afd(&a) && auto_e_completo(&a));
    CHECA(afd_minimiza(&a, &reduzido) == 0 && reduzido.n_est == 2);
}

int main(void) {
    for (size_t i = 0; i < sizeof arquivos / sizeof arquivos[0]; i++)
        valida_exemplo(arquivos[i]);
    valida_palavras("exemplos/palavras.txt");
    valida_palavras("exemplos/palavras_afn.txt");
    valida_palavras("exemplos/palavras_afd.txt");
    valida_categorias();
    return FIM_TESTES();
}
