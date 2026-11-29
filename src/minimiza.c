/* minimiza.c - completar, remover inalcancaveis, minimizar e complemento (P3). */
#include <stdio.h>
#include <string.h>
#include "minimiza.h"

/* Torna um AFD completo (total): se faltar alguma transicao (q, s), cria um
 * unico estado morto (sumidouro nao-final com auto-laco em todos os simbolos)
 * e direciona todas as transicoes vazias para ele. Necessario antes da
 * minimizacao, do complemento e do produto cartesiano, sem mudar a linguagem. */
int afd_completa(const Automato *in, Automato *out) {
    char nome[TAM_NOME];
    int morto;
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_completa: entrada não é um AFD\n");
        return 1;
    }
    auto_copia(in, out);
    if (auto_e_completo(out)) return 0;                 /* ja e completo */
    auto_nome_unico(out, "morto", nome);
    if ((morto = auto_adiciona_estado(out, nome)) < 0) {
        fprintf(stderr, "afd_completa: já há %d estados, não cabe o estado morto\n", MAX_EST);
        return 1;
    }
    for (int q = 0; q < out->n_est; q++)
        for (int s = 0; s < out->n_sim; s++)
            if (conj_e_vazio(out->delta[q][s]))
                auto_adiciona_transicao(out, q, s, morto);
    return 0;
}

/* Calcula o conjunto (bitset) de estados alcancaveis a partir de a->ini
 * por ponto fixo: enquanto uma iteracao descobrir novos destinos pelas
 * transicoes do alfabeto, expande o conjunto alc. */
static Conj alcancaveis(const Automato *a) {
    Conj alc = a->ini, ant;
    do {
        ant = alc;
        for (int q = 0; q < a->n_est; q++)
            if (CONJ_TEM(alc, q))
                for (int s = 0; s < a->n_sim; s++)
                    conj_une(&alc, a->delta[q][s]);
    } while (!conj_igual(alc, ant));
    return alc;
}

/* Remove estados que nao podem ser atingidos a partir do estado inicial.
 * Renumera os estados alcancaveis preservando a ordem original e remapeia
 * inicial, finais e transicoes (necessario antes da minimizacao de AFD). */
int afd_remove_inalcancaveis(const Automato *in, Automato *out) {
    static Automato src;                                /* static: ~280 KB fora da pilha */
    Conj alc;
    int novo[MAX_EST];
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_remove_inalcancaveis: entrada não é um AFD\n");
        return 1;
    }
    src = *in;
    alc = alcancaveis(&src);
    auto_zera(out);
    auto_define_desc(out, src.desc);
    for (int s = 0; s < src.n_sim; s++) auto_adiciona_simbolo(out, src.alfa[s]);
    for (int q = 0; q < src.n_est; q++)
        novo[q] = CONJ_TEM(alc, q) ? auto_adiciona_estado(out, src.nome[q]) : -1;
    for (int q = 0; q < src.n_est; q++) {
        if (novo[q] < 0) continue;
        if (CONJ_TEM(src.ini, q)) conj_poe(&out->ini, novo[q]);
        if (CONJ_TEM(src.fin, q)) conj_poe(&out->fin, novo[q]);
        for (int s = 0; s < src.n_sim; s++) {
            int d = conj_primeiro(src.delta[q][s]);
            if (d >= 0 && d < src.n_est) auto_adiciona_transicao(out, novo[q], s, novo[d]);
        }
    }
    return 0;
}

/* Passo base de Myhill-Nerode: marca dist[i][j] = 1 (i < j) quando exatamente
 * um entre i e j e final (a palavra vazia ja separa os dois estados). */
static void marca_base(const Automato *a, char dist[MAX_EST][MAX_EST]) {
    memset(dist, 0, sizeof(char) * MAX_EST * MAX_EST);
    for (int i = 0; i < a->n_est; i++)
        for (int j = i + 1; j < a->n_est; j++)
            if (CONJ_TEM(a->fin, i) != CONJ_TEM(a->fin, j))
                dist[i][j] = 1;
}

/* Passo indutivo de Myhill-Nerode: se de (i, j) algum simbolo s leva a um par
 * (p, r) ja marcado como distinguivel, entao (i, j) tambem e distinguivel.
 * Repete ate ponto fixo (nenhum novo par marcado na rodada). */
static void propaga(const Automato *a, char dist[MAX_EST][MAX_EST]) {
    static int destino[MAX_EST][MAX_SIM];       /* delta(q, s) ja como indice (-1 se nao ha) */
    int mudou;
    for (int q = 0; q < a->n_est; q++)
        for (int s = 0; s < a->n_sim; s++) destino[q][s] = conj_primeiro(a->delta[q][s]);
    do {
        mudou = 0;
        for (int i = 0; i < a->n_est; i++)
            for (int j = i + 1; j < a->n_est; j++) {
                if (dist[i][j]) continue;
                for (int s = 0; s < a->n_sim; s++) {
                    int p = destino[i][s];
                    int r = destino[j][s];
                    int u = p < r ? p : r, v = p < r ? r : p;
                    if (p >= 0 && r >= 0 && p != r && dist[u][v]) {
                        dist[i][j] = 1;
                        mudou = 1;
                        break;
                    }
                }
            }
    } while (mudou);
}

/* Agrupa estados equivalentes (pares nao marcados em dist) em classes.
 * Cada estado j entra na classe do menor i < j equivalente a ele, ou abre
 * uma nova classe se nao for equivalente a nenhum anterior. */
static int agrupa(int n_est, char dist[MAX_EST][MAX_EST],
                  int classe[MAX_EST], Conj grupos[MAX_EST]) {
    int n_classes = 0;
    for (int j = 0; j < n_est; j++) {
        classe[j] = -1;
        for (int i = 0; i < j; i++)
            if (!dist[i][j]) {
                classe[j] = classe[i];
                conj_poe(&grupos[classe[i]], j);
                break;
            }
        if (classe[j] < 0) {
            grupos[n_classes] = CONJ_UNITARIO(j);
            classe[j] = n_classes++;
        }
    }
    return n_classes;
}

/* Nome da classe: se tiver 1 estado, mantem o nome original; se fundir varios,
 * monta "{q1,q3}" (ou usa o representante se passar de TAM_NOME - 1). */
static void nome_classe(const Automato *b, const Automato *out, Conj grupo, char nome[TAM_NOME]) {
    char buf[MAX_EST * TAM_NOME + 3] = "{";
    int rep = conj_primeiro(grupo);
    if (conj_conta(grupo) == 1) {
        auto_nome_unico(out, b->nome[rep], nome);
        return;
    }
    for (int q = 0; q < b->n_est; q++)
        if (CONJ_TEM(grupo, q)) {
            if (buf[1]) strcat(buf, ",");
            strcat(buf, b->nome[q]);
            if (strlen(buf) >= TAM_NOME) break;         /* ja nao cabe: usa o representante */
        }
    strcat(buf, "}");
    auto_nome_unico(out, strlen(buf) < TAM_NOME ? buf : b->nome[rep], nome);
}

/* Constroi o AFD minimizado: um estado por classe de equivalencia, inicial na
 * classe do inicial de b, final se o representante e final, e transicoes
 * delta'(c, s) = classe[delta(rep, s)]. */
static void monta(const Automato *b, const int classe[MAX_EST],
                  const Conj grupos[MAX_EST], int n_classes, Automato *out) {
    char nome[TAM_NOME];
    auto_zera(out);
    auto_define_desc(out, b->desc);
    for (int s = 0; s < b->n_sim; s++) auto_adiciona_simbolo(out, b->alfa[s]);
    for (int c = 0; c < n_classes; c++) {
        nome_classe(b, out, grupos[c], nome);
        auto_adiciona_estado(out, nome);
    }
    for (int c = 0; c < n_classes; c++) {
        int rep = conj_primeiro(grupos[c]);
        if (conj_intersecta(grupos[c], b->ini)) conj_poe(&out->ini, c);
        if (CONJ_TEM(b->fin, rep)) conj_poe(&out->fin, c);
        for (int s = 0; s < b->n_sim; s++) {
            int d = conj_primeiro(b->delta[rep][s]);
            if (d >= 0) auto_adiciona_transicao(out, c, s, classe[d]);
        }
    }
}

/* Minimiza um AFD pela tabela de pares distinguiveis (Myhill-Nerode):
 * remove inalcancaveis, torna o AFD completo (mantendo o estado morto se
 * houver transicao indefinida), marca pares distinguiveis e funde equivalentes. */
int afd_minimiza(const Automato *in, Automato *out) {
    static Automato alc, b;                             /* static: ~280 KB cada, fora da pilha */
    static char dist[MAX_EST][MAX_EST];
    static Conj grupos[MAX_EST];
    int classe[MAX_EST], n_classes;
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_minimiza: entrada não é AFD (converta antes pelo menu)\n");
        return 1;
    }
    if (afd_remove_inalcancaveis(in, &alc) != 0) return 1;
    if (afd_completa(&alc, &b) != 0) return 1;
    marca_base(&b, dist);
    propaga(&b, dist);
    n_classes = agrupa(b.n_est, dist, classe, grupos);
    monta(&b, classe, grupos, n_classes, out);
    return 0;
}

/* Constroi o complemento de um AFD: L(out) = Sigma* - L(in).
 * Primeiro completa o AFD (para que palavras que caiam em transicao
 * inexistente vao para o estado morto e passem a ser aceitas no complemento)
 * e depois inverte os estados finais: fin' = {0..n-1} - fin. */
int afd_complemento(const Automato *in, Automato *out) {
    if (!in || !out || !auto_e_afd(in)) {
        fprintf(stderr, "afd_complemento: entrada não é AFD (converta antes pelo menu)\n");
        return 1;
    }
    if (afd_completa(in, out) != 0) return 1;
    out->fin = conj_menos(conj_todos(out->n_est), out->fin);
    return 0;
}
