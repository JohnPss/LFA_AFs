# Plano do Trabalho de LFA — Manipulador de Autômatos Finitos em C puro

Repositório: https://github.com/JohnPss/LFA_AFs (hoje vazio, só `JohnPss` tem acesso)
Equipe: 4 pessoas · Linguagem: C99 puro (ponto extra) · Meta: nota máxima

---

## 1. Requisitos (extraídos do quadro) e como cada um será entendido

| # | Requisito do quadro | Entendimento / algoritmo | Dono |
|---|---|---|---|
| 1 | Converter **AFN de múltiplos estados (iniciais)** → AFN-λ | Criar 1 novo estado inicial `qi` com transição λ para cada inicial antigo. Se só houver 1 inicial, devolve cópia. | P1 |
| 2 | Converter **AFN-λ → AFN** | Fecho-λ: `δ'(q,a) = fecho(δ(fecho(q), a))`; `q` é final se `fecho(q)` contém final. Remove a coluna λ. | P2 |
| 3 | Converter **AFN → AFD** | Construção de subconjuntos, só estados alcançáveis. Estado vazio vira estado morto `∅`. | P2 |
| 4 | **Minimizar AFD** | (a) tornar completo, (b) remover inalcançáveis, (c) tabela de pares distinguíveis (Myhill-Nerode), (d) fundir classes. | P3 |
| 5 | **Testar palavras** por terminal, palavras-teste e arquivo `.txt` | Simulação com conjunto de estados (funciona para AFD, AFN e AFN-λ). Palavras-teste do JSON: executa a bateria aceitas/rejeitadas. Terminal: loop interativo. Arquivo: 1 palavra por linha. Linha vazia = palavra vazia ε. | P4 |
| 6 | **União** (AFD-2: 2 autômatos) | Produto cartesiano; final se `f1 OU f2`. | P4 |
| 7 | **Interseção** (AFD-2) | Produto cartesiano; final se `f1 E f2`. | P4 |
| 8 | **Subtração** (AFD-2) | Produto cartesiano; final se `f1 E NÃO f2` (A − B). | P4 |
| 9 | **Complemento** (AFD-1: 1 autômato) | Completar o AFD (estado morto) e inverter finais. | P3 |
| 10 | **Exportar AFs** | Salvar em `.json` (formato principal, reimportável) e `.txt` (legado) + extras: `.dot` (Graphviz) e `.jff` (JFLAP). | P1 |

> "AFD-2" / "AFD-1" no quadro = a operação recebe 2 / 1 autômatos. Para 6–8, se os alfabetos forem diferentes, usamos a união dos alfabetos e completamos cada AFD antes (documentar no relatório).

**Decisão implementada para o relatório (itens 6–8):** a linguagem de cada entrada é considerada sobre o alfabeto comum `ΣA ∪ ΣB`, mantendo primeiro a ordem dos símbolos de A e depois os novos de B. Uma transição ausente, inclusive para símbolo que não existia no alfabeto original, vai ao estado morto não-final. A busca em largura parte do par de estados iniciais e cria apenas pares alcançáveis; cada símbolo leva ao par dos destinos correspondentes. O predicado de final muda por operação: `fa ∨ fb` (união), `fa ∧ fb` (interseção) e `fa ∧ ¬fb` (A−B). O produto usa até 64 estados e o alfabeto até 16 símbolos; exceder os limites retorna erro, sem produzir resultado no menu.

**Definições confirmadas com o professor (quadro de requisitos — `docs/enunciado-quadro.png`):**
- **Formato de arquivo imposto:** Sim, **formato JSON** contendo múltiplos autômatos por arquivo, transições no formato `[origem, DESTINO, simbolo]` (símbolo por último), transição λ indicada por `'&'` e chave opcional de `"palavras-teste"` (com listas `"aceitas"` e `"rejeitadas"`). O formato `.txt` original permanece aceito como legado (selecionado pela extensão).
- **Vários estados iniciais:** Sim, múltiplos estados iniciais são permitidos e expressos no JSON como lista em `"estados-iniciais"` (e no `.txt` legado em `iniciais:`).
- **Item 1:** Confirmado: conversão de autômato com múltiplos estados iniciais para AFN-λ criando novo inicial único com transições λ para os antigos iniciais.
- **Apresentação e relatório:** Mantidos conforme o cronograma e estrutura das fases M3 e M4.

---

## 2. Decisões de projeto para ser SIMPLES de explicar

1. **Um único tipo `Automato`** para AFD/AFN/AFN-λ. Não existem 3 structs.
2. **Sem `malloc`.** Vetores de tamanho fixo → zero vazamento, zero ponteiro quebrado, fácil de explicar.
3. **Conjunto de estados = `unsigned long long` (bitmask).** Bit `i` ligado = estado `i` no conjunto. União = `|`, interseção = `&`, pertence = `(m >> i) & 1`. Isso simplifica fecho-λ, subconjuntos e simulação.
4. **λ é a coluna extra** da tabela de transição (símbolo `&` no arquivo).
5. Funções pequenas (≤ 30 linhas), nomes em português, **um comentário "o que e por quê" por função**.
6. `-std=c99 -Wall -Wextra -pedantic -Werror` sem nenhum warning.

```c
#define MAX_EST 64     /* limite pelo bitmask de 64 bits */
#define MAX_SIM 16     /* símbolos do alfabeto */
#define LAMBDA  MAX_SIM /* coluna extra da tabela */
typedef unsigned long long Conj;

typedef struct {
    int  n_est, n_sim;
    char nome[MAX_EST][32];     /* nome de cada estado */
    char alfa[MAX_SIM];         /* símbolos */
    Conj ini, fin;              /* conjuntos de iniciais e finais */
    Conj delta[MAX_EST][MAX_SIM + 1];  /* delta[q][a] = conjunto de destinos */
} Automato;
```
Limite de 64 estados é declarado no relatório. Se um AFD resultante estourar 64 (subconjuntos/produto), o programa **avisa e aborta a operação** (não crasha). Alternativa: subir `MAX_EST` para 128 usando `Conj` de 2 `ull` — só se o professor exigir autômatos maiores.

### Formato de arquivo oficial (JSON — formato principal)

O formato oficial de entrada definido pelo professor no quadro (ver `docs/enunciado-quadro.png`) é **JSON**, estruturado para comportar **múltiplos autômatos** por arquivo e baterias opcionais de testes:

```json
{
  "automato1": {
    "alfabeto": ["a","b"],
    "estados": ["Q0","Q1","Q2"],
    "estados-finais": ["Q2"],
    "estados-iniciais": ["Q0"],
    "transicoes": [
      ["Q0","Q0","a"],
      ["Q0","Q0","b"],
      ["Q0","Q1","a"],
      ["Q1","Q2","b"],
      ["Q1","Q2","&"]
    ],
    "palavras-teste": {
      "aceitas": ["abab","ab"],
      "rejeitadas": ["abb","bbb"]
    }
  },
  "automato2": { ... }
}
```

**Regras do formato JSON:**
- **Múltiplos autômatos por arquivo:** o objeto raiz contém um ou mais autômatos indexados por chave (ex.: `"automato1"`, `"automato2"`, até 63 caracteres). Ao carregar com `auto_le_arquivo` (opção 1 do menu), todos entram na lista; `auto_le` valida o arquivo inteiro e carrega o primeiro autômato.
- **Transições:** lista de triplas `[origem, DESTINO, simbolo]` — note que o **símbolo fica por último**, conforme o modelo do quadro.
- **Transição lambda (λ):** representada por `'&'`.
- **Símbolos:** strings com exatamente 1 caractere visível ASCII (sem espaços, caracteres de controle, `'#'` ou `'&'`; máximo 16 símbolos).
- **Múltiplos iniciais:** suportados pela chave `"estados-iniciais"`, contendo 1 ou mais estados.
- **Ordem das chaves e duplicidade:** a ordem das chaves dentro do autômato é livre, mas chaves duplicadas (nomes de autômatos na raiz, campos do autômato como `"palavras-teste"` ou subchaves `"aceitas"`/`"rejeitadas"`) são rejeitadas com erro.
- **Notação flexível de conjuntos:** no quadro foram usados `{ }`; o parser aceita tanto listas JSON padrão `[ ... ]` quanto `{ ... }` contendo apenas strings.
- **Palavras-teste (opcional):** bloco `"palavras-teste"` integrado com `"aceitas"` e `"rejeitadas"` (máximo de 64 palavras por lista, `MAX_PALAVRAS = 64`, com até 127 caracteres cada, `TAM_PALAVRA - 1`; exceder esses limites gera erro com linha).
- **Validação estática e escape:** estados devem ter de 1 a 31 caracteres visíveis (sem espaços, controle ou `'#'`; máximo 64 estados) e tokens de string até 511 caracteres (nunca truncam silenciosamente). Na exportação `.json`, `"` e `\` (além de `\n`, `\r`, `\t`) são escapados em nomes, símbolos e palavras.

#### Formato `.txt` (legado)
Mantido para retrocompatibilidade, ativado automaticamente quando o arquivo possui extensão `.txt`:
```
# comentário
alfabeto: a b
estados: q0 q1 q2
iniciais: q0
finais: q2
transicoes:
q0 a q1
q0 & q2
q1 b q1 q2
```
- `&` = λ; formato `origem simbolo destino...`; linhas iniciadas por `#` são comentários.
- Parser valida tudo e reporta erro com **número da linha** (estado inexistente, símbolo fora do alfabeto, sem inicial…).

---

## 3. Estrutura do repositório

```
LFA_AFs/
├── README.md            # como compilar/usar, formato de arquivo, exemplos
├── Makefile             # make · make test · make clean · make valgrind
├── src/
│   ├── automato.h/.c    # struct, helpers de Conj, criar/copiar     (P1)
│   ├── io.h/.c          # ler .json (principal) e .txt (legado), imprimir tabela (P1)
│   ├── exporta.h/.c     # salvar .json, .txt, .dot, .jff            (P1)
│   ├── conv.h/.c        # item 1 (P1) · itens 2 e 3 (P2)
│   ├── minimiza.h/.c    # completar, alcançáveis, minimizar, complemento (P3)
│   ├── simula.h/.c      # testar palavra, modo terminal/arquivo     (P4)
│   ├── produto.h/.c     # união, interseção, subtração              (P4)
│   └── main.c           # menu (P1)
├── exemplos/            # arquivos .json e .txt (AFN, AFN-λ, AFD, palavras)
├── tests/
│   ├── equiv.c          # verificador de equivalência por força bruta (P3)
│   ├── run_tests.sh     # roda todos os casos e compara com esperado
│   └── casos/           # entrada + saída esperada
├── docs/                # relatório, slides, roteiro de apresentação
└── .github/             # PR template, issue templates, CODEOWNERS, CI
```
Cada pessoa mexe em **arquivos diferentes** → quase nenhum conflito de merge.

### Menu do programa
```
 1) Carregar automato (.json/.txt)  6) Uniao          (AFD-2)
 2) Varios iniciais -> AFN-lambda   7) Intersecao     (AFD-2)
 3) AFN-lambda -> AFN               8) Subtracao A-B  (AFD-2)
 4) AFN -> AFD                      9) Complemento    (AFD-1)
 5) Minimizar AFD                   T) Testar palavras
 E) Exportar (.json/.txt/.dot/.jff) P) Palavras-teste (auto)
 M) Mostrar automato                L) Listar automatos
 0) Sair
```
Há uma **lista de autômatos carregados e gerados**: a opção 1 carrega **todos os autômatos presentes no arquivo** (.json ou .txt). Cada operação pede o índice do autômato na lista (ou de A e B para operações binárias 6–8). A opção `P` (bem como a subopção `p` dentro de `T) Testar palavras`, que oferece `t/a/p` para terminal, arquivo ou palavras-teste) executa automaticamente os casos de `palavras-teste` do autômato selecionado. Toda operação imprime a tabela do resultado e oferece exportar (`.json`, `.txt`, `.dot`, `.jff`).

---

## 4. Divisão de trabalho (cada um explica o que fez)

| Pessoa | Responsabilidade | Itens do quadro | Carga |
|---|---|---|---|
| **P1 — JohnPss** (líder/integração) | Esqueleto do repo, Makefile, struct, parser, impressão, menu, exportação, README, revisão final de PRs | 1, 10 (+ base de tudo) | alta no início, média depois |
| **P2 — @peixotoigor** | Fecho-λ, AFN-λ→AFN, subconjuntos AFN→AFD, casos de teste de conversão | 2, 3 | média-alta |
| **P3 — @joaovitor3105** | Completar AFD, remover inalcançáveis, minimização, complemento, **verificador de equivalência** (oráculo de testes) | 4, 9 | média-alta |
| **P4 — @Lucas-Roseno** | Simulação (terminal + arquivo), produto cartesiano (união/interseção/subtração), arquivos de palavras | 5, 6, 7, 8 | média-alta |

Todos: escrever os próprios testes, o próprio trecho do relatório e **os próprios slides**. **Regra de ouro:** cada pessoa deve conseguir explicar o código dos outros em nível alto; revisão cruzada de PR serve para isso (ver §7).

Revisor cruzado (anel): P1 revisa P2 · P2 revisa P3 · P3 revisa P4 · P4 revisa P1.

---

## 5. Cronograma (ajustar ao prazo real — datas relativas ao prazo D)

| Fase | Quando | Entregas |
|---|---|---|
| **0 — Setup** | D-21 a D-19 | Repo, Makefile, struct e parser em `main`, labels, milestones, board, CI. Reunião: fechar formato de arquivo e interface das funções (§6). |
| **1 — Núcleo** | D-19 a D-12 | Itens 1–9 implementados em branches separadas, cada um com ≥ 3 exemplos. |
| **2 — Integração** | D-12 a D-8 | Menu completo, exportação, testes cruzados (saída de um módulo alimenta o outro). |
| **3 — Rigor** | D-8 a D-4 | Casos extremos, valgrind, `-fsanitize=address,undefined`, equivalência por força bruta, revisão de código de ponta a ponta. |
| **4 — Entrega** | D-4 a D | Relatório, slides, ensaio de apresentação, tag `v1.0`. **Congelar código em D-2** (só correção de bug). |

Reuniões de 15 min, 2×/semana, com o quadro aberto (o que fiz, o que farei, bloqueio).

---

## 6. Contrato de interface (definir na Fase 0 para todos trabalharem em paralelo)

```c
/* automato.h / io.h / exporta.h (P1) */
#define MAX_PALAVRAS  64
#define TAM_PALAVRA   128
#define TAM_AUTO_NOME 64

typedef struct {
    int n_aceitas;
    int n_rejeitadas;
    char aceitas[MAX_PALAVRAS][TAM_PALAVRA];
    char rejeitadas[MAX_PALAVRAS][TAM_PALAVRA];
} PalavrasTeste;

void auto_zera(Automato *a);
int  auto_le(const char *arq, Automato *a);            /* 0 = ok, !=0 erro (msg em stderr); suporta .json e .txt legado */
int  auto_le_arquivo(const char *arq, Automato *lista, char nomes[][TAM_AUTO_NOME],
                     PalavrasTeste *testes, int max, int *n);
void auto_imprime(const Automato *a);
int  auto_salva_txt(const Automato *a, const char *arq);
int  auto_salva_dot(const Automato *a, const char *arq);
int  auto_salva_jff(const Automato *a, const char *arq);
int  auto_salva_json(const Automato *a, const char *arq);
int  auto_salva_json_com_testes(const Automato *a, const char *arq,
                               const char *nome, const PalavrasTeste *testes);

/* conv.h */
int  multi_ini_para_afnlambda(const Automato *in, Automato *out);   /* 1  P1 */
int  afnlambda_para_afn(const Automato *in, Automato *out);         /* 2  P2 */
int  afn_para_afd(const Automato *in, Automato *out);               /* 3  P2 */
Conj fecho_lambda(const Automato *a, Conj s);                       /*    P2 */

/* minimiza.h */
int  afd_completa(const Automato *in, Automato *out);               /*    P3 */
int  afd_remove_inalcancaveis(const Automato *in, Automato *out);   /*    P3 */
int  afd_minimiza(const Automato *in, Automato *out);               /* 4  P3 */
int  afd_complemento(const Automato *in, Automato *out);            /* 9  P3 */

/* simula.h */
int  aceita(const Automato *a, const char *palavra);                /* 5  P4 */
int  testa_palavras_automato(const Automato *a, const PalavrasTeste *t);
void testa_terminal(const Automato *a);                             /* 5  P4 */
int  testa_arquivo(const Automato *a, const char *arq);             /* 5  P4 */

/* produto.h */
int  afd_uniao(const Automato *a, const Automato *b, Automato *o);        /* 6 P4 */
int  afd_intersecao(const Automato *a, const Automato *b, Automato *o);   /* 7 P4 */
int  afd_subtracao(const Automato *a, const Automato *b, Automato *o);    /* 8 P4 */
```
Todas retornam `0` em sucesso e `≠0` em erro (ex.: estourou `MAX_EST`, entrada não é AFD). **Ninguém altera a assinatura sem abrir issue e avisar o grupo.** Para destravar, P1 publica na Fase 0 os `.h` com stubs que compilam.

---

## 7. Fluxo no GitHub (parte extra, mas vale pontos de organização)

### 7.1 Branches e commits
- `main` protegida: só entra por PR, ≥ 1 aprovação, sem push direto.
- Branches: `feat/<item>-<descricao>` (ex.: `feat/03-afn-para-afd`), `fix/…`, `docs/…`, `test/…`.
- Commits curtos no padrão: `feat: adiciona fecho-lambda`, `fix: ...`, `test: ...`, `docs: ...`.
- Rebase/merge de `main` na sua branch antes de abrir PR. Merge por **squash** (histórico limpo).

### 7.2 Pull Request
Template `.github/pull_request_template.md`:
```
## O que mudou
## Issue relacionada   (Closes #N)
## Como testar         (comandos + arquivo de exemplo)
## Checklist
- [ ] compila sem warnings (make)
- [ ] make test passa
- [ ] valgrind/ASan limpo
- [ ] comentários explicando o algoritmo
- [ ] README/exemplos atualizados
```
Revisor segue o anel do §4 e **roda** o código, não só lê.

### 7.3 Labels
`item-1`…`item-10`, `core`, `testes`, `docs`, `bug`, `extra`, `bloqueado`, `prioridade-alta`.

### 7.4 Milestones
`M0 Setup` · `M1 Núcleo (itens 1-9)` · `M2 Integração` · `M3 Rigor` · `M4 Entrega`.

### 7.5 Kanban (GitHub Projects, visão Board)
Colunas: **Backlog → A fazer → Em andamento → Em revisão (PR) → Feito**.
Automação: issue com PR aberto vai para "Em revisão"; PR mergeado fecha a issue e move para "Feito". Limite informal: máx. 2 cards "Em andamento" por pessoa.

### 7.6 Issues (cada uma com responsável, label, milestone, critérios de aceite)

**M0 — Setup (P1)**
- #1 Estrutura do repo, Makefile, flags, `.gitignore`, README esqueleto — P1
- #2 Templates de PR/issue, labels, milestones, proteção de `main`, CODEOWNERS — P1
- #3 CI (GitHub Actions: `make` + `make test` com gcc) — P1
- #4 Definir formato de arquivo (.json do quadro e legado .txt) + contrato de funções (§2 e §6) com stubs — P1 *(todos revisam)*

**M1 — Núcleo**
- #5 `automato.c`: struct, helpers de `Conj`, cópia, zera — P1
- #6 `io.c`: parser JSON (principal) e .txt (legado) com erros por linha + `auto_imprime` (tabela) — P1
- #7 **Item 1** AFN múltiplos iniciais → AFN-λ — P1
- #8 **Item 2a** `fecho_lambda` (com ciclos de λ) — P2
- #9 **Item 2b** AFN-λ → AFN — P2
- #10 **Item 3** AFN → AFD (subconjuntos, nomes `{q0,q1}`, `∅`) — P2
- #11 `afd_completa` + `afd_remove_inalcancaveis` — P3
- #12 **Item 4** minimização por tabela de pares — P3
- #13 **Item 9** complemento — P3
- #14 **Item 5a** `aceita()` com conjuntos (AFD/AFN/AFN-λ) — P4
- #15 **Item 5b** modo terminal e modo arquivo — P4
- #16 `produto_base()` (construção comum com função de "final") — P4
- #17 **Itens 6, 7, 8** união/interseção/subtração sobre o produto — P4

**M2 — Integração**
- #18 `main.c`: menu, lista de autômatos, escolha de A/B — P1
- #19 **Item 10** exportar `.json`, `.txt`, `.dot`, `.jff` (reimportar o `.json`/`.txt` dá o mesmo autômato) — P1
- #20 Exemplos em `exemplos/` (.json e .txt, ≥ 2 por tipo) e palavras-teste — P4
- #21 Verificador de equivalência `tests/equiv.c` (enumera palavras até tamanho N) — P3
- #22 `run_tests.sh` + casos esperados de conversão — P2

**M3 — Rigor**
- #23 Casos extremos (§8) cobertos por teste — todos (1 cada área)
- #24 valgrind + ASan/UBSan limpos — P1
- #25 Revisão cruzada completa do código e comentários — todos
- #26 Teste do fluxo completo: AFN-λ → AFN → AFD → min → complemento → export → reimport — P2

**M4 — Entrega**
- #27 Relatório (algoritmos, decisões, limites, exemplos) — todos (cada um sua seção); P1 consolida
- #28 Slides + roteiro de apresentação (quem fala o quê) — todos
- #29 Ensaio de demonstração + perguntas e respostas (§10) — todos
- #30 Release `v1.0` + congelamento — P1

---

## 8. Casos extremos obrigatórios (onde se perde nota)

- AFN-λ com **ciclo de λ** (q0 -λ→ q1 -λ→ q0) → fecho não pode entrar em loop.
- Estado inicial **já final** (aceita ε); linha vazia no arquivo de palavras = ε.
- Sem estados finais (linguagem vazia); sem transição para algum símbolo (AFD incompleto).
- Vários estados iniciais; um inicial só; inicial sem saídas.
- AFN→AFD gerando estado `∅`; AFD com estados inalcançáveis; AFD **já mínimo** (devolve igual).
- **Complemento de AFD incompleto** (erro clássico: esquecer de completar antes de inverter).
- Subtração: usar `A ∩ ¬B` sobre o **alfabeto comum**; alfabetos diferentes entre A e B.
- Estouro de `MAX_EST` → mensagem clara, sem crash.
- Arquivo inexistente, linha mal formada, símbolo fora do alfabeto → erro legível.
- Palavra com símbolo fora do alfabeto → REJEITADA com aviso (não crasha).
- Nomes de estado repetidos; transição repetida (deve ser idempotente).

---

## 9. Estratégia de testes (para provar que está perfeito)

1. **Oráculo por força bruta** (`tests/equiv.c`): dado dois autômatos, testa **todas** as palavras até tamanho 8–10 e compara aceitação. Usos:
   - AFN-λ ≡ AFN ≡ AFD ≡ AFD mínimo (itens 1–4);
   - união aceita `w` ⇔ `A` aceita ou `B` aceita (6); interseção (7); `A−B` (8);
   - complemento aceita `w` ⇔ original rejeita (9);
   - exportar → reimportar ≡ original (10).
2. Verificar que o **minimizado tem o nº de estados esperado** (conferir à mão em ≥ 3 exemplos clássicos de livro/slides do professor).
3. Reproduzir **exemplos da aula/lista de exercícios** do professor e conferir com o JFLAP (o `.jff` exportado deve abrir no JFLAP).
4. `make test` roda tudo; CI roda a cada PR.
5. Compilar com `-fsanitize=address,undefined` e rodar o mesmo conjunto; valgrind no final.

---

## 10. Preparar a explicação (apresentação/arguição)

- **Roteiro de demo (~10 min):** carregar .json com autômatos (opção 1 carrega todos) → converter AFN-λ p/ AFN → AFD → minimizar → testar palavras (palavras-teste do JSON, terminal e arquivo) → carregar 2º AFD → união/interseção/subtração → complemento → exportar (.json, .dot, .jff) e abrir no Graphviz/JFLAP.
- Cada pessoa apresenta **seus** itens, mas o grupo treina trocar de papel.
- **Folha de cola de 1 página por algoritmo:** ideia em 2 linhas, exemplo pequeno desenhado, complexidade, onde está no código.
- Perguntas prováveis: por que bitmask? por que limite de 64? como evita loop no fecho-λ? por que completar antes do complemento? por que o produto cobre união/interseção/subtração com a mesma função? por que a minimização por pares é correta?
- Relatório curto (3–6 págs): problema, decisões (§2), algoritmos, formato de arquivo, como compilar/usar, testes, limitações.

---

## 11. Critérios de "pronto" (Definition of Done) para cada item

1. Compila sem warnings. 2. Passa nos testes do próprio item **e** na equivalência por força bruta. 3. Tratou os casos extremos aplicáveis (§8). 4. Comentado de forma que o colega explique. 5. Exemplo em `exemplos/` + linha no README. 6. PR aprovado por outro membro e mergeado.

## 12. Riscos e mitigação

| Risco | Mitigação |
|---|---|
| Formato de entrada diferente do esperado pelo professor | Mitigado: formato JSON oficial do quadro do professor documentado e suportado como principal; .txt legado preservado |
| Alguém atrasar | Quadro visível; revisão cruzada; P1 e P3 se ajudam (núcleo ↔ minimização) |
| Conflitos de merge | Um módulo por pessoa; PRs pequenos |
| Código que só o autor entende | Revisão em anel + cada um explica um item alheio no ensaio |
| Estouro de estados no produto/subconjuntos | Limite documentado + erro claro; opção de subir `MAX_EST` |
| Deixar pra última hora | Congelamento em D-2; fase de rigor dedicada |

---

## 13. Próximos passos imediatos

1. Formato JSON oficializado e alinhado com o quadro do professor (§1 e §2).
2. Passar os **usuários do GitHub** de P2, P3 e P4 → convidar como colaboradores (hoje só `JohnPss` é atribuível a issues).
3. P1 publica o esqueleto (Fase 0) → criar labels, milestones, board e as 30 issues já com responsáveis.
4. Cada um clona, cria branch `feat/…` e começa pelo seu primeiro issue.
