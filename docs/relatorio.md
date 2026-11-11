# Relatório Técnico — Manipulador de Autômatos Finitos (`LFA_AFs`)

**Disciplina:** Linguagens Formais e Autômatos (CEFET)  
**Linguagem:** C99 puro (`-std=c99 -Wall -Wextra -pedantic -Werror`), sem bibliotecas externas  
**Equipe:** João Siqueira (`@JohnPss`), Igor Peixoto (`@peixotoigor`), João Vitor Lobato Romualdo (`@joaovitor3105`) e Lucas Roseno Medeiros Araújo (`@Lucas-Roseno`)  
**Repositório:** <https://github.com/JohnPss/LFA_AFs>

---

## 1. Introdução e Requisitos

Este trabalho apresenta o projeto e a implementação do **`LFA_AFs`**, uma ferramenta em C99 puro para leitura, conversão, minimização, operações de fechamento, simulação de palavras e exportação de Autômatos Finitos Determinísticos (AFD), Não Determinísticos (AFN) e Não Determinísticos com movimentos vazios (AFN-$\lambda$).

Conforme especificado no enunciado da disciplina (`docs/enunciado-quadro.png`), o sistema atende integralmente aos **10 requisitos funcionais** listados na Tabela 1:

| # | Requisito Funcional | Módulo / Arquivo | Função Principal | Responsável |
|---|---|---|---|---|
| **1** | Converter AFN de múltiplos estados iniciais $\rightarrow$ AFN-$\lambda$ | `src/conv.c` | `multi_ini_para_afnlambda()` | P1 (`@JohnPss`) |
| **2** | Converter AFN-$\lambda \rightarrow$ AFN | `src/conv.c` | `fecho_lambda()`, `afnlambda_para_afn()` | P2 (`@peixotoigor`) |
| **3** | Converter AFN $\rightarrow$ AFD (construção de subconjuntos) | `src/conv.c` | `afn_para_afd()` | P2 (`@peixotoigor`) |
| **4** | Minimizar AFD (Myhill-Nerode / tabela de pares) | `src/minimiza.c` | `afd_minimiza()` | P3 (`@joaovitor3105`) |
| **5** | Testar palavras (terminal, arquivo `.txt` e `palavras-teste`) | `src/simula.c` | `aceita()`, `testa_terminal()`, `testa_arquivo()`, `testa_palavras_automato()` | P4 (`@Lucas-Roseno`) |
| **6** | União de dois AFDs ($A \cup B$) | `src/produto.c` | `afd_uniao()` | P4 (`@Lucas-Roseno`) |
| **7** | Interseção de dois AFDs ($A \cap B$) | `src/produto.c` | `afd_intersecao()` | P4 (`@Lucas-Roseno`) |
| **8** | Subtração de dois AFDs ($A - B$) | `src/produto.c` | `afd_subtracao()` | P4 (`@Lucas-Roseno`) |
| **9** | Complemento de um AFD ($\overline{A} = \Sigma^* - L(A)$) | `src/minimiza.c` | `afd_complemento()` | P3 (`@joaovitor3105`) |
| **10** | Exportar autômatos (`.json`, `.txt`, `.dot`, `.jff`) | `src/exporta.c` | `auto_salva_json_com_testes()`, `auto_salva_txt()`, `auto_salva_dot()`, `auto_salva_jff()` | P1 (`@JohnPss`) |

---

## 2. Decisões de Projeto

Para garantir simplicidade, ausência de vazamentos de memória e facilidade de explicação por qualquer integrante da equipe, foram adotadas cinco decisões arquiteturais centrais:

### 2.1 Tipo único `Automato` para AFD, AFN e AFN-$\lambda$
Matematicamente, todo AFD é um caso particular de AFN (em que $|\delta(q, a)| \le 1$ e $|I| = 1$) e todo AFN é um AFN-$\lambda$ sem transições $\lambda$. Em vez de manter três estruturas de dados separadas, todo o sistema opera sobre um único `struct Automato` (`src/automato.h`):

```c
#define MAX_EST  64          /* limite imposto pelo bitmask de 64 bits */
#define MAX_SIM  16          /* simbolos do alfabeto */
#define LAMBDA   MAX_SIM     /* coluna extra de delta usada para transicoes-lambda */
#define TAM_NOME 32          /* nomes de estado tem no maximo 31 caracteres */

typedef unsigned long long Conj;

typedef struct {
    int  n_est, n_sim;
    char nome[MAX_EST][TAM_NOME];       /* nome de cada estado */
    char alfa[MAX_SIM];                 /* simbolos do alfabeto */
    Conj ini, fin;                      /* conjuntos de estados iniciais e finais */
    Conj delta[MAX_EST][MAX_SIM + 1];   /* delta[q][a] = conjunto de destinos */
} Automato;
```

As transições $\lambda$ ocupam a coluna extra `LAMBDA = MAX_SIM` da matriz `delta`. Predicados como `auto_e_afd()` e `auto_e_completo()` inspecionam a estrutura em tempo de execução para verificar se um autômato satisfaz as restrições de um AFD (exatamente 1 estado inicial, coluna `LAMBDA` zerada e no máximo 1 destino por par estado-símbolo).

### 2.2 Conjuntos de estados como Bitmask de 64 bits (`Conj`)
Cada conjunto de estados é representado por um inteiro sem sinal de 64 bits (`unsigned long long`). O bit $i$ ligado (`1ULL << i`) indica que o estado de índice $i$ pertence ao conjunto:
- **União ($C_1 \cup C_2$):** `c1 | c2` em $O(1)$;
- **Interseção ($C_1 \cap C_2$):** `c1 & c2` em $O(1)$;
- **Pertinência ($i \in C$):** `((c >> i) & 1ULL)` (`CONJ_TEM(c, i)`) em $O(1)$;
- **Cardinalidade ($|C|$):** `conj_conta(c)` usando o algoritmo de Brian Kernighan (`c &= c - 1`);
- **Complemento em $\{0, \dots, n-1\}$:** `~c & conj_todos(n)`, onde `conj_todos(n)` trata explicitamente $n = 64$ (`~0ULL`) para evitar comportamento indefinido (*Undefined Behavior*) de deslocamento `1ULL << 64` em C99.

### 2.3 Alocação estática (zero `malloc`) e limites `MAX_EST = 64`, `MAX_SIM = 16`
Não há uso de `malloc`/`free` em nenhum ponto do projeto. Um `Automato` ocupa cerca de $11\text{ KB}$ e pode ser copiado por atribuição direta (`*dst = *src`). Caso uma operação de subconjuntos ou produto cartesiano ultrapasse `MAX_EST = 64` estados ou `MAX_SIM = 16` símbolos, a função emite diagnóstico claro em `stderr` e aborta a operação retornando código de erro ($\neq 0$), sem corromper memória nem encerrar o programa.

### 2.4 Formato de Entrada JSON (principal) e `.txt` (legado)
Seguindo a especificação definida pelo professor no quadro (`docs/enunciado-quadro.png`), o formato principal é **JSON**, permitindo declarar **múltiplos autômatos em um mesmo arquivo** e incluir baterias opcionais de validação (`"palavras-teste"`):

```json
{
  "automato1": {
    "alfabeto": ["a", "b"],
    "estados": ["Q0", "Q1", "Q2"],
    "estados-finais": ["Q2"],
    "estados-iniciais": ["Q0"],
    "transicoes": [
      ["Q0", "Q0", "a"],
      ["Q0", "Q0", "b"],
      ["Q0", "Q1", "a"],
      ["Q1", "Q2", "b"],
      ["Q1", "Q2", "&"]
    ],
    "palavras-teste": {
      "aceitas": ["abab", "ab"],
      "rejeitadas": ["abb", "bbb"]
    }
  }
}
```

Regras e justificativas do formato:
1. **Múltiplos autômatos:** cada chave na raiz define um autômato independente (até 63 caracteres).
2. **Transições `[origem, destino, simbolo]`:** o símbolo fica na **última posição** da tripla, exatamente como no modelo do quadro.
3. **Convenção `'&'` para $\lambda$ e símbolos de 1 caractere:** cada símbolo do alfabeto possui 1 caractere ASCII visível (`c > ' '` e `c < 127`, exceto `'#'` e `'&'`). O caractere `'&'` é reservado para representar a transição vazia ($\lambda$), evitando problemas de codificação multibyte UTF-8 na indexação de `char`.
4. **Notação flexível `[]` e `{}`:** como no quadro do professor conjuntos foram grafados com chaves `{ }`, o parser aceita tanto colchetes JSON padrão `[...]` quanto `{...}` contendo strings.
5. **Retrocompatibilidade com `.txt` legado:** a extensão do arquivo seleciona automaticamente o parser (`.json` aciona o parser JSON; `.txt` aciona o parser legado linha a linha com cabeçalhos `alfabeto:`, `estados:`, `iniciais:`, `finais:`, `transicoes:`).

---

## 3. Algoritmos Implementados

### 3.1 Leitura e Parser JSON / `.txt` (`src/io.c` — P1)
O parser JSON foi implementado do zero em C99 por **descida recursiva** sobre um analisador léxico próprio (`JsonLex`), sem bibliotecas externas:
1. **Léxico (`json_lex_avanca`):** consome o buffer do arquivo rastreando número de linha (`tok_linha`), ignora espaços e comentários (`#` ou `//`), reconhece pontuação (`{ } [ ] : ,`) e decodifica strings com sequências de escape (`\"`, `\\`, `\n`, `\r`, `\t`), rejeitando tokens maiores que 511 bytes sem truncamento silencioso.
2. **Coleta desacoplada da ordem das chaves (`le_automato_json`):** lê os campos `alfabeto`, `estados`, `estados-iniciais`, `estados-finais`, `transicoes` e o bloco opcional `palavras-teste` (`aceitas` e `rejeitadas`, até 64 palavras de 127 caracteres) em qualquer ordem para uma estrutura intermediária `AutomatoTemp`, rejeitando chaves duplicadas ou desconhecidas.
3. **Validação semântica (`monta_automato_json`):** após ler o objeto completo, verifica a presença das 5 chaves obrigatórias, unicidade e validade dos símbolos e estados, existência de pelo menos 1 estado inicial e pertinência de todos os estados e símbolos referenciados nas transições. Qualquer erro reporta `arquivo:linha: mensagem`.

---

### 3.2 Item 1 — AFN de múltiplos estados iniciais $\rightarrow$ AFN-$\lambda$ (`src/conv.c` — P1)

- **Ideia:** se o autômato possui $|I| > 1$ estados iniciais, cria-se um único novo estado inicial $q_i$ (com nome único gerado por `auto_nome_unico(out, "qi", nome)`) e adicionam-se transições $\lambda$ de $q_i$ para cada estado inicial original. Se $|I| \le 1$, devolve cópia inalterada.
- **Pseudocódigo:**
  ```text
  se |in.ini| <= 1: retorna cópia(in)
  qi <- cria_estado_unico(out, "qi")
  out.delta[qi][LAMBDA] <- in.ini
  out.ini <- { qi }
  ```
- **Exemplo (`exemplos/multi_inicial.txt`):** iniciais `{q0, p0}` passam a ser alcançados via $\lambda$ a partir de `qi`:

```mermaid
flowchart LR
    ini([""]) --> qi((qi))
    qi -- "λ (&)" --> q0((q0))
    qi -- "λ (&)" --> p0((p0))
    q0 -- "a" --> q1(((q1)))
    p0 -- "b" --> p1(((p1)))
```

---

### 3.3 Item 2 — AFN-$\lambda \rightarrow$ AFN (`src/conv.c` — P2)

- **Ideia:** primeiro calcula-se o **fecho-$\lambda$** ($E(q)$) de cada estado por busca em profundidade (DFS com pilha explícita e bitmask `fecho` como conjunto de visitados, evitando laços infinitos em ciclos de $\lambda$). Em seguida, para cada estado $q$ e símbolo $a \in \Sigma$:
  $$\delta'(q, a) = E\!\left(\bigcup_{p \in E(q)} \delta(p, a)\right)$$
  Além disso, $q$ torna-se final se $E(q) \cap F \neq \emptyset$. Por fim, zera-se a coluna `LAMBDA`.
- **Pseudocódigo:**
  ```text
  para cada estado q em Q:
      fecho_q <- fecho_lambda(in, {q})
      se (fecho_q & in.fin) != 0: out.fin |= {q}
      para cada símbolo s em Sigma:
          out.delta[q][s] <- fecho_lambda(in, move(in, fecho_q, s))
      out.delta[q][LAMBDA] <- 0
  ```
- **Exemplo (`exemplos/afnlambda_exemplo.txt` — linguagem $a^*b^*$):**

```mermaid
flowchart LR
    subgraph "Antes (AFN-λ)"
        q0((q0)) -- "a" --> q0
        q0 -- "λ" --> q1(((q1)))
        q1 -- "b" --> q1
    end
    subgraph "Depois (AFN sem λ)"
        p0(((q0))) -- "a" --> p0
        p0 -- "a" --> p1(((q1)))
        p0 -- "b" --> p1
        p1 -- "b" --> p1
    end
```

---

### 3.4 Item 3 — AFN $\rightarrow$ AFD (`src/conv.c` — P2)

- **Ideia:** **construção de subconjuntos** (*powerset construction*) gerando apenas os subconjuntos **alcançáveis** em largura (BFS). O estado inicial do AFD é $S_0 = E(\text{ini})$. Para cada subconjunto $S$ na fila e cada símbolo $a$, o destino é $U = E(\text{move}(S, a))$. Se $U = \emptyset$ e for alcançado, cria-se o estado morto nomeado `"∅"`. Um subconjunto $S$ é final no AFD se $S \cap F_{\text{AFN}} \neq \emptyset$.
- **Pseudocódigo:**
  ```text
  fila[0] <- fecho_lambda(in, in.ini); total <- 1
  para atual de 0 até total - 1:
      para cada símbolo s em Sigma:
          dest <- fecho_lambda(in, move(in, fila[atual], s))
          se dest não está em fila: cadastra(fila, dest)
          out.delta[atual][s] <- { indice(fila, dest) }
  ```
- **Exemplo (`exemplos/quadro_exemplo.json`):** de `Q0` com $a \to \{Q0, Q1\}$ e $Q1 \xrightarrow{\lambda} Q2$, a construção gera 3 subconjuntos alcançáveis:

```mermaid
flowchart LR
    S0(("{Q0}")) -- "a" --> S1((("{Q0,Q1,Q2}")))
    S0 -- "b" --> S0
    S1 -- "a" --> S1
    S1 -- "b" --> S2((("{Q0,Q2}")))
    S2 -- "a" --> S1
    S2 -- "b" --> S0
```

---

### 3.5 Item 4 — Minimização de AFD (`src/minimiza.c` — P3)

- **Ideia:** aplica o teorema de **Myhill-Nerode** via algoritmo de preenchimento de tabela de pares distinguíveis (*table-filling*), precedido por duas etapas de normalização:
  1. `afd_remove_inalcancaveis()`: obtém o ponto fixo dos estados alcançáveis a partir de `ini` e renumera o autômato;
  2. `afd_completa()`: se houver alguma transição indefinida $\delta(q, s) = \emptyset$, adiciona um único estado sumidouro não-final (`"morto"`) com auto-laço em todos os símbolos;
  3. `marca_base()`: marca `dist[i][j] = 1` ($i < j$) para todo par em que exatamente um estado é final (distinguíveis por $\varepsilon$);
  4. `propaga()`: repete até ponto fixo — se `dist[i][j] == 0` e existe símbolo $s$ tal que $p = \delta(i,s)$ e $r = \delta(j,s)$ estão marcados como distinguíveis, marca `dist[i][j] = 1`;
  5. `agrupa()` e `monta()`: estados não marcados entre si são fundidos na mesma classe de equivalência (nomeada `"{q0,q1}"`), originando o AFD mínimo completo.
- **Pseudocódigo:**
  ```text
  alc <- afd_remove_inalcancaveis(in)
  b   <- afd_completa(alc)
  marca pares (i, j) onde final(i) != final(j)
  enquanto houver mudança:
      para cada par (i, j) não marcado e símbolo s:
          se dist[delta(i, s)][delta(j, s)] == 1:
              dist[i][j] <- 1
  funde estados com dist[i][j] == 0 em classes e monta out
  ```
- **Exemplo (`exemplos/min_6estados.txt` — linguagem $a^*ba^*$, reduzindo 6 $\rightarrow$ 3 estados):**
  - Classes equivalentes: $\{q_0, q_1\}$ (antes do `'b'`), $\{q_2, q_3, q_4\}$ (finais, após um `'b'`) e $q_5$ (morto, após segundo `'b'`).

```mermaid
flowchart LR
    C0(("{q0,q1}")) -- "a" --> C0
    C0 -- "b" --> C1((("{q2,q3,q4}")))
    C1 -- "a" --> C1
    C1 -- "b" --> C2(("q5"))
    C2 -- "a,b" --> C2
```

---

### 3.6 Item 9 — Complemento de AFD (`src/minimiza.c` — P3)

- **Ideia:** para obter $L(\overline{A}) = \Sigma^* - L(A)$, é indispensável **completar o AFD antes** de inverter os estados finais. Caso contrário, palavras que caem em transições inexistentes continuariam rejeitadas tanto no autômato original quanto no complemento. Após `afd_completa()`, invertem-se os bits de `fin` dentro do universo de estados válidos com `conj_todos(out->n_est)`.
- **Pseudocódigo:**
  ```text
  out <- afd_completa(in)
  out.fin <- (~out.fin) & conj_todos(out.n_est)
  ```
- **Exemplo (`exemplos/complemento_incompleto.txt` — aceita apenas `"ab"`):** ao completar, cria-se `morto`; ao inverter finais, `q0`, `q1` e `morto` tornam-se finais e `q2` deixa de ser final.

```mermaid
flowchart LR
    q0(((q0))) -- "a" --> q1(((q1)))
    q0 -- "b" --> m(((morto)))
    q1 -- "b" --> q2((q2))
    q1 -- "a" --> m
    q2 -- "a,b" --> m
    m -- "a,b" --> m
```

---

### 3.7 Item 5 — Simulação e Teste de Palavras (`src/simula.c` — P4)

- **Ideia:** `aceita(a, palavra)` simula qualquer autômato (AFD, AFN ou AFN-$\lambda$) mantendo o **conjunto de estados ativos** como um `Conj` (bitmask), sem necessidade de converter antes nem fazer *backtracking*:
  1. Conjunto inicial ativo: `atual = fecho_lambda(a, a->ini)`;
  2. Para cada caractere $c$ da palavra: busca o índice do símbolo $s$ (se $s < 0$, rejeita imediatamente) e atualiza `atual = fecho_lambda(a, avanca(a, atual, s))`;
  3. Ao fim da cadeia, aceita se e somente se `(atual & a->fin) != 0`.
- **Três modos de execução:**
  - **Palavras-teste do JSON (`testa_palavras_automato`):** valida automaticamente todas as cadeias em `"aceitas"` e `"rejeitadas"`, exibindo `esperado vs obtido [OK/FALHOU]` e o placar final;
  - **Modo terminal (`testa_terminal`):** laço interativo em que linha vazia representa $\varepsilon$, símbolos fora do alfabeto geram aviso explícito e `:sair` (ou `EOF`) encerra;
  - **Modo arquivo (`testa_arquivo`):** lê uma palavra por linha (tratando `\r\n` e linhas longas), imprime o veredito de cada uma e totaliza aceitas e rejeitadas.

---

### 3.8 Itens 6, 7 e 8 — União, Interseção e Subtração (`src/produto.c` — P4)

- **Ideia:** as três operações binárias sobre AFDs compartilham a mesma construção de **produto cartesiano alcançável** (`produto_base()`), parametrizada apenas pelo critério de estado final (`enum Modo { UNIAO, INTERSECAO, SUBTRACAO }`):
  1. **Unificação de alfabetos (`unifica_alfabetos` + `remapeia`):** constrói $\Sigma = \Sigma_A \cup \Sigma_B$ e alinha as colunas de transição de $A$ e $B$;
  2. **Completude (`afd_completa`):** completa $A$ e $B$ sobre $\Sigma$ (símbolos ausentes no alfabeto original de um autômato levam ao seu estado morto);
  3. **Busca em largura de pares alcançáveis (`percorre_pares`):** parte de $(q_{0A}, q_{0B})$ e expande $\delta((p, q), s) = (\delta_A(p, s), \delta_B(q, s))$.
  4. **Regra de estado final (`par_final`):**
     - **União ($A \cup B$):** $p \in F_A \lor q \in F_B$
     - **Interseção ($A \cap B$):** $p \in F_A \land q \in F_B$
     - **Subtração ($A - B = A \cap \overline{B}$):** $p \in F_A \land q \notin F_B$
- **Exemplo (`exemplos/op_a.txt` = nº par de `'a'`; `exemplos/op_b.txt` = termina em `'b'`):**

```mermaid
flowchart LR
    p0(("par,nao_b")) -- "a" --> p1(("impar,nao_b"))
    p0 -- "b" --> p2(("par,fim_b"))
    p1 -- "a" --> p0
    p1 -- "b" --> p3(("impar,fim_b"))
    p2 -- "a" --> p1
    p2 -- "b" --> p2
    p3 -- "a" --> p0
    p3 -- "b" --> p3
```
- Finais em cada operação sobre o mesmo grafo acima:
  - **União:** `{par,nao_b}`, `{par,fim_b}`, `{impar,fim_b}`
  - **Interseção:** `{par,fim_b}`
  - **Subtração ($A - B$):** `{par,nao_b}`

---

### 3.9 Item 10 — Exportação (`.json`, `.txt`, `.dot`, `.jff`) (`src/exporta.c` — P1)

O formato de saída é escolhido automaticamente pela extensão do arquivo:
- **`.json` (`auto_salva_json_com_testes`):** formato principal do professor, escapando caracteres especiais (`"`, `\`, `\n`, `\r`, `\t`) e preservando o nome do autômato e o bloco `"palavras-teste"` (garantindo *round-trip* exato ao reimportar com `auto_le_arquivo`);
- **`.txt` (`auto_salva_txt`):** formato legado em texto plano, também 100% reimportável;
- **`.dot` (`auto_salva_dot`):** grafo direcionado para o **Graphviz** (`rankdir=LR`, `doublecircle` para estados finais, setas de entrada para iniciais e rótulos agrupados `a,b` ou `λ`);
- **`.jff` (`auto_salva_jff`):** XML compatível com o **JFLAP**, posicionando estados em grade (`100 + 150*(q%6)`, `100 + 150*(q/6)`) para visualização imediata. Caso o autômato possua múltiplos estados iniciais, orienta o usuário a aplicar o Item 1 antes de exportar para o JFLAP.

---

## 4. Estratégia de Testes e Garantia de Qualidade

A verificação do projeto combina quatro camadas automatizadas executadas por `make test`:

1. **Oráculo de equivalência por força bruta (`tests/equiv.c` e binário `bin/equiv` — P3):**
   - Enumera recursivamente todas as palavras de comprimento $0 \dots N$ ($N = 8$ por padrão, com trava de segurança em $|\Sigma|^N \le 5 \times 10^6$) sobre a união dos alfabetos de dois autômatos e verifica se `aceita(res, w) == pred(aceita(a, w), aceita(b, w))`.
   - Valida automaticamente equivalência de conversões e minimização (`equivalentes`), complemento (`propriedade_complemento`), união (`propriedade_uniao`), interseção (`propriedade_intersecao`) e subtração (`propriedade_subtracao`), devolvendo a **menor palavra contraexemplo** caso haja divergência.
   - Em arquivos `.json`, realiza validação cruzada com as listas `"aceitas"` e `"rejeitadas"` de `"palavras-teste"` (`equivalentes_com_testes`), distinguindo autômatos diferentes (exit code `1`) de palavra-teste inconsistente no JSON (exit code `3`).
2. **Testes unitários por módulo e catálogo de exemplos (`tests/test_*.c`):**
   - 11 executáveis de teste cobrindo todos os módulos (`test_automato`, `test_io`, `test_exporta`, `test_multi_ini`, `test_afnlambda`, `test_afn_para_afd`, `test_minimiza`, `test_simula`, `test_produto`, `test_equiv`, `test_exemplos`) e casos extremos (ciclos de $\lambda$, $\varepsilon$, linguagem vazia, AFD incompleto no complemento, limite de 64 estados, alfabetos distintos no produto).
3. **Fluxo integrado ponta a ponta (`tests/fluxo.sh`, `tests/test_menu.sh`, `tests/test_simula_modes.sh`):**
   - Exercita o binário `bin/lfa` via `stdin` encadeando todas as opções do menu, exportando para `.json`/`.txt`, reimportando e comprovando a equivalência com `bin/equiv`.
4. **Sanitizers, análise estática e *fuzzing* (`Makefile` + `tests/fuzz_parser.sh`):**
   - Alvos `make test-asan` (GCC AddressSanitizer + UBSan), `make test-o2` (`-O2`), `make test-clang` (Clang `-Wshadow -Wconversion` + ASan/UBSan), `make test-msan` (Clang MemorySanitizer) e `make valgrind`, além de *fuzzing* de mutação de bytes e truncamento sobre os parsers `.json` e `.txt`.

---

## 5. Como Compilar e Usar

### 5.1 Compilação e suíte de testes
```sh
make            # compila bin/lfa e bin/equiv (-std=c99 -Wall -Wextra -pedantic -Werror)
make test       # executa toda a suíte (unitários, menu, oráculo e fluxo ponta a ponta)
make test-asan  # executa toda a suíte + fuzzer sob AddressSanitizer e UBSan
make valgrind   # executa a suíte sob Valgrind (se instalado)
```

### 5.2 Uso interativo (menu) e linha de comando
Ao executar `./bin/lfa`, o programa exibe o menu principal mantendo uma lista de até 32 autômatos em memória:
```text
========================= LFA_AFs =========================
 1) Carregar automato (.json/.txt)  6) Uniao          (AFD-2)
 2) Varios iniciais -> AFN-lambda   7) Intersecao     (AFD-2)
 3) AFN-lambda -> AFN               8) Subtracao A-B  (AFD-2)
 4) AFN -> AFD                      9) Complemento    (AFD-1)
 5) Minimizar AFD                   T) Testar palavras
 E) Exportar (.json/.txt/.dot/.jff) P) Palavras-teste (auto)
 M) Mostrar automato                L) Listar automatos
 0) Sair
```
Utilitários de linha de comando:
- `./bin/lfa --mostra exemplos/quadro_exemplo.json`: imprime a tabela de transição de todos os autômatos do arquivo;
- `./bin/equiv exemplos/varios_automatos.json afn_exemplo afd_par_a 8`: compara dois autômatos por força bruta até tamanho 8 e valida suas `palavras-teste`.

---

## 6. Limitações e Trabalho Futuro

1. **Limite de 64 estados (`MAX_EST = 64`) e 16 símbolos (`MAX_SIM = 16`):** decorrente da representação de conjuntos em um único `unsigned long long`. Caso a construção de subconjuntos ($2^n$) ou o produto cartesiano ($|Q_A| \times |Q_B|$) exceda 64 estados alcançáveis, a operação avisa o usuário e aborta com segurança. Como trabalho futuro, `Conj` pode ser estendido para um vetor de 2 ou 4 palavras de 64 bits (128 ou 256 estados).
2. **Símbolos de 1 byte ASCII visível:** cada símbolo do alfabeto é representado por 1 `char` ASCII visível (exceto `'&'` e `'#'`). Suporte a símbolos multi-caractere ou UTF-8 completo exigiria tabela de símbolos por string.
3. **Complexidade da minimização:** o algoritmo de preenchimento de tabela executa em $O(n^3 |\Sigma|)$ no pior caso (completamente instantâneo para $n \le 64$). Para autômatos com milhares de estados, o algoritmo de Hopcroft ($O(|\Sigma| n \log n)$) seria uma evolução natural.

---

## 7. Divisão de Trabalho

Todos os integrantes participaram da definição do contrato de interfaces, casos extremos e revisão cruzada em anel (`P1 -> P2 -> P3 -> P4 -> P1`), conforme registrado nas issues e Pull Requests do repositório:

| Integrante | Papel | Módulos e Entregas Principais | Issues | Pull Requests |
|---|---|---|---|---|
| **João Siqueira** (`@JohnPss`) | P1 (Líder) | Núcleo `automato.c`, parsers `.json` e `.txt` (`io.c`), Item 1 (`multi_ini_para_afnlambda`), Item 10 (`exporta.c`), menu (`main.c`), CI e sanitizers | #1–#7, #18, #19, #24, #25, #44 | #31–#35, #40, #41, #45–#47, #49, #56 |
| **Igor Peixoto** (`@peixotoigor`) | P2 | Item 2 (`fecho_lambda`, `afnlambda_para_afn`), Item 3 (`afn_para_afd`), suíte de testes e fluxo ponta a ponta (`fluxo.sh`) | #8, #9, #10, #22, #23, #26 | #36, #54, #55 |
| **João Vitor Lobato** (`@joaovitor3105`) | P3 | `afd_completa`, `afd_remove_inalcancaveis`, Item 4 (`afd_minimiza`), Item 9 (`afd_complemento`) e oráculo por força bruta (`tests/equiv.c`, `bin/equiv`) | #11, #12, #13, #21 | #38, #42, #43, #48 |
| **Lucas Roseno** (`@Lucas-Roseno`) | P4 | Item 5 (`aceita`, modos terminal, arquivo e palavras-teste em `simula.c`), Itens 6–8 (`produto.c`) e catálogo de exemplos (`exemplos/`) | #14–#17, #20 | #39, #51–#53 |

---

## 8. Referências

1. HOPCROFT, J. E.; MOTWANI, R.; ULLMAN, J. D. *Introdução à Teoria de Autômatos, Linguagens e Computação*. 2ª ed. Rio de Janeiro: Campus / Elsevier, 2002.
2. SIPSER, M. *Introdução à Teoria da Computação*. 2ª ed. São Paulo: Cengage Learning, 2007.
3. MENEZES, P. B. *Linguagens Formais e Autômatos*. 6ª ed. Porto Alegre: Bookman, 2010.
4. Notas de aula e especificação de requisitos em quadro da disciplina de Linguagens Formais e Autômatos — CEFET (`docs/enunciado-quadro.png`).
