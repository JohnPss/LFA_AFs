# Relatório Técnico — Manipulador de Autômatos Finitos (`LFA_AFs`)

**Disciplina:** Linguagens Formais e Autômatos (CEFET)  
**Linguagem:** C99 puro (`-std=c99 -Wall -Wextra -pedantic -Werror`), sem bibliotecas externas  
**Equipe:** João Siqueira (`@JohnPss`), Igor Peixoto (`@peixotoigor`), João Vitor Lobato Romualdo (`@joaovitor3105`) e Lucas Roseno Medeiros Araújo (`@Lucas-Roseno`)  
**Repositório:** <https://github.com/JohnPss/LFA_AFs>

---

## 1. Introdução e Requisitos

Este trabalho apresenta o projeto e a implementação do **`LFA_AFs`**, uma ferramenta em C99 puro para leitura, conversão, minimização, operações de fechamento, simulação de palavras e exportação de Autômatos Finitos Determinísticos (AFD), Não Determinísticos (AFN) e Não Determinísticos com movimentos vazios (AFN-λ).

Conforme especificado no enunciado da disciplina (`docs/enunciado-quadro.png`), o sistema atende integralmente aos **10 requisitos funcionais** listados na Tabela 1:

| # | Requisito Funcional | Módulo / Arquivo | Função Principal | Responsável |
|---|---|---|---|---|
| **1** | Converter AFN de múltiplos estados iniciais → AFN-λ | `src/conv.c` | `multi_ini_para_afnlambda()` | P1 (`@JohnPss`) |
| **2** | Converter AFN-λ → AFN | `src/conv.c` | `fecho_lambda()`, `afnlambda_para_afn()` | P2 (`@peixotoigor`) |
| **3** | Converter AFN → AFD (construção de subconjuntos) | `src/conv.c` | `afn_para_afd()` | P2 (`@peixotoigor`) |
| **4** | Minimizar AFD (Myhill-Nerode / tabela de pares) | `src/minimiza.c` | `afd_minimiza()` | P3 (`@joaovitor3105`) |
| **5** | Testar palavras (terminal, arquivo `.txt` de palavras e `palavras-teste`) | `src/simula.c` | `aceita()`, `testa_terminal()`, `testa_arquivo()`, `testa_palavras_automato()` | P4 (`@Lucas-Roseno`) |
| **6** | União de dois AFDs (A ∪ B) | `src/produto.c` | `afd_uniao()` | P4 (`@Lucas-Roseno`) |
| **7** | Interseção de dois AFDs (A ∩ B) | `src/produto.c` | `afd_intersecao()` | P4 (`@Lucas-Roseno`) |
| **8** | Subtração de dois AFDs (A − B) | `src/produto.c` | `afd_subtracao()` | P4 (`@Lucas-Roseno`) |
| **9** | Complemento de um AFD (Ā = Σ* − L(A)) | `src/minimiza.c` | `afd_complemento()` | P3 (`@joaovitor3105`) |
| **10** | Exportar autômatos (`.json`, `.dot`, `.jff`) para `output/` | `src/exporta.c` | `auto_salva_json_com_testes()`, `auto_salva_dot()`, `auto_salva_jff()` | P1 (`@JohnPss`) |

---

## 2. Decisões de Projeto

Para garantir simplicidade, ausência de vazamentos de memória e facilidade de explicação por qualquer integrante da equipe, foram adotadas cinco decisões arquiteturais centrais:

### 2.1 Tipo único `Automato` para AFD, AFN e AFN-λ
Matematicamente, todo AFD é um caso particular de AFN (em que |δ(q, a)| ≤ 1 e |I| = 1) e todo AFN é um AFN-λ sem transições λ. Em vez de manter três estruturas de dados separadas, todo o sistema opera sobre um único `struct Automato` (`src/automato.h`):

```c
#define MAX_EST  256         /* estados: 4 palavras de 64 bits no bitset */
#define MAX_SIM  32          /* simbolos do alfabeto */
#define LAMBDA   MAX_SIM     /* coluna extra de delta usada para transicoes-lambda */
#define TAM_NOME 32          /* nomes de estado tem no maximo 31 caracteres */
#define TAM_DESC 128         /* descricao legivel ("descricao" no JSON) */

typedef struct { unsigned long long w[CONJ_PALAVRAS]; } Conj;   /* CONJ_PALAVRAS = 4 */

typedef struct {
    int  n_est, n_sim;
    char desc[TAM_DESC];                /* descricao opcional ("" = sem descricao) */
    char nome[MAX_EST][TAM_NOME];       /* nome de cada estado */
    char alfa[MAX_SIM];                 /* simbolos do alfabeto */
    Conj ini, fin;                      /* conjuntos de estados iniciais e finais */
    Conj delta[MAX_EST][MAX_SIM + 1];   /* delta[q][a] = conjunto de destinos */
} Automato;
```

As transições λ ocupam a coluna extra `LAMBDA = MAX_SIM` da matriz `delta`. Predicados como `auto_e_afd()` e `auto_e_completo()` inspecionam a estrutura em tempo de execução para verificar se um autômato satisfaz as restrições de um AFD (exatamente 1 estado inicial, coluna `LAMBDA` zerada e no máximo 1 destino por par estado-símbolo).

### 2.2 Conjuntos de estados como bitset de 256 bits (`Conj`)
Cada conjunto de estados é um bitset de 4 palavras de 64 bits (`unsigned long long w[4]`). O bit `i % 64` da palavra `i / 64` ligado indica que o estado `i` pertence ao conjunto. Como C não tem operadores para structs, as operações são funções `static inline` em `automato.h`, todas O(4):
- **União (C₁ ∪ C₂):** `conj_uniao(c1, c2)` (ou `conj_une(&c1, c2)` para `c1 |= c2`);
- **Interseção / diferença:** `conj_inter(c1, c2)`, `conj_menos(c1, c2)`; `conj_intersecta(c1, c2)` testa se há elemento comum;
- **Pertinência (i ∈ C):** `CONJ_TEM(c, i)`; inserir/remover: `conj_poe(&c, i)`, `conj_tira(&c, i)`;
- **Igualdade e vazio:** `conj_igual(c1, c2)`, `conj_e_vazio(c)`;
- **Cardinalidade (|C|):** `conj_conta(c)` usando o algoritmo de Brian Kernighan (`x &= x - 1`) em cada palavra;
- **Percorrer os elementos:** `for (CONJ_CADA(q, c))` visita só os bits ligados (`conj_primeiro`/`conj_proximo`, que pulam palavras zeradas), o que mantém o fecho-λ e a simulação rápidos com 256 estados;
- **Complemento em {0, …, n−1}:** `conj_menos(conj_todos(n), c)`; `conj_todos(n)` monta palavra a palavra, sem o deslocamento indefinido `1ULL << 64`.

### 2.3 Alocação estática (zero `malloc`) e limites `MAX_EST = 256`, `MAX_SIM = 32`
Não há uso de `malloc`/`free` em nenhum ponto do projeto. Um `Automato` ocupa cerca de 280 KB e pode ser copiado por atribuição direta (`*dst = *src`); por isso as cópias de trabalho dentro das funções (produto, minimização, conversões, menu) são variáveis `static`, fora da pilha. Caso uma operação de subconjuntos, produto cartesiano ou complemento (que pode precisar do estado morto) ultrapasse `MAX_EST = 256` estados, ou o alfabeto comum passe de `MAX_SIM = 32` símbolos, a função emite diagnóstico claro em `stderr` (`mais de 256 estados`, `produto excede 256 estados alcançáveis`, `o AFD passaria de 256 estados`...) e aborta a operação retornando código de erro (`!= 0`), sem corromper memória nem encerrar o programa. Os limites antigos eram 64 estados e 16 símbolos (um único `unsigned long long`).

### 2.4 Formato de Entrada JSON
Seguindo a especificação definida pelo professor no quadro (`docs/enunciado-quadro.png`), o formato de entrada é **JSON** (único formato aceito para autômatos), permitindo declarar **múltiplos autômatos em um mesmo arquivo** e incluir baterias opcionais de validação (`"palavras-teste"`):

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
3. **Convenção `'&'` para λ e símbolos de 1 caractere:** cada símbolo do alfabeto possui 1 caractere ASCII visível (`c > ' '` e `c < 127`, exceto `'#'` e `'&'`). O caractere `'&'` é reservado para representar a transição vazia (λ), evitando problemas de codificação multibyte UTF-8 na indexação de `char`. Nas transições também são aceitos `"λ"` e `"ε"` (UTF-8) como equivalentes a `"&"`; a exportação continua escrevendo `"&"`.
4. **Notação flexível `[]` e `{}`:** como no quadro do professor conjuntos foram grafados com chaves `{ }`, o parser aceita tanto colchetes JSON padrão `[...]` quanto `{...}` contendo strings.
5. **Só JSON para autômatos:** qualquer outra extensão é recusada com `arquivo: formato não suportado`. Arquivos `.txt` servem apenas como **listas de palavras** para o Item 5 (uma palavra por linha; linha vazia, ou só `&`/`ε`, = λ), como pede o quadro ("por arquivo text").
6. **`"palavras-teste"` dentro ou fora do autômato:** na foto do quadro (`docs/input-format.jpeg`) o bloco aparece no nível raiz, ao lado de `"automato1"`. O parser aceita as duas posições; **fora, ele vale para o autômato imediatamente anterior no arquivo** (`exemplos/quadro_professor.json`). É erro se não houver autômato antes ou se esse autômato já tiver palavras-teste.
7. **Variações aceitas (compatibilidade):** `"descricao"` (string opcional, rótulo legível mostrado na listagem e antes da tabela e preservado nas exportações) e `"estado-inicial": "q0"` (singular) no lugar de `"estados-iniciais"`. As duas formas juntas no mesmo autômato são erro; a exportação usa sempre o plural.

---

## 3. Algoritmos Implementados

### 3.1 Leitura e Parser JSON (`src/io.c` — P1)
O parser JSON foi implementado do zero em C99 por **descida recursiva** sobre um analisador léxico próprio (`JsonLex`), sem bibliotecas externas:
1. **Léxico (`json_lex_avanca`):** consome o buffer do arquivo rastreando número de linha (`tok_linha`), ignora espaços e comentários (`#` ou `//`), reconhece pontuação (`{ } [ ] : ,`) e decodifica strings com sequências de escape (`\"`, `\\`, `\n`, `\r`, `\t`), rejeitando tokens maiores que 511 bytes sem truncamento silencioso.
2. **Coleta desacoplada da ordem das chaves (`le_automato_json`):** lê os campos `alfabeto`, `estados`, `estados-iniciais` (ou `estado-inicial`), `estados-finais`, `transicoes`, `descricao` e o bloco opcional `palavras-teste` (`aceitas` e `rejeitadas`, até 64 palavras de 127 caracteres) em qualquer ordem para uma estrutura intermediária `AutomatoTemp`, rejeitando chaves duplicadas ou desconhecidas. Na raiz, uma chave `palavras-teste` é associada ao autômato lido logo antes (`le_pt_raiz`).
3. **Validação semântica (`monta_automato_json`):** após ler o objeto completo, verifica a presença das 5 chaves obrigatórias, unicidade e validade dos símbolos e estados, existência de pelo menos 1 estado inicial e pertinência de todos os estados e símbolos referenciados nas transições. Qualquer erro reporta `arquivo:linha: mensagem`.

---

### 3.2 Item 1 — AFN de múltiplos estados iniciais → AFN-λ (`src/conv.c` — P1)

- **Ideia:** se o autômato possui |I| > 1 estados iniciais, cria-se um único novo estado inicial `qi` (com nome único gerado por `auto_nome_unico(out, "qi", nome)`) e adicionam-se transições λ de `qi` para cada estado inicial original. Se |I| ≤ 1, devolve cópia inalterada.
- **Pseudocódigo:**
  ```text
  se |in.ini| <= 1: retorna cópia(in)
  qi <- cria_estado_unico(out, "qi")
  out.delta[qi][LAMBDA] <- in.ini
  out.ini <- { qi }
  ```
- **Exemplo (`exemplos/multi_inicial.json`):** iniciais `{q0, p0}` passam a ser alcançados via λ a partir de `qi`:

```mermaid
flowchart LR
    ini(["início"]) --> qi(("qi"))
    qi -- "λ (&)" --> q0(("q0"))
    qi -- "λ (&)" --> p0(("p0"))
    q0 -- "a" --> q1((("q1")))
    p0 -- "b" --> p1((("p1")))
```

---

### 3.3 Item 2 — AFN-λ → AFN (`src/conv.c` — P2)

- **Ideia:** primeiro calcula-se o **fecho-λ** (`E(q)`) de cada estado por busca em profundidade (DFS com pilha explícita e bitset `fecho` como conjunto de visitados, evitando laços infinitos em ciclos de λ). Em seguida, para cada estado `q` e símbolo `a ∈ Σ`:
  - `δ'(q, a) = E( ⋃_{p ∈ E(q)} δ(p, a) )`
  - Além disso, `q` torna-se final se `E(q) ∩ F ≠ ∅`. Por fim, zera-se a coluna `LAMBDA`.
- **Pseudocódigo:**
  ```text
  para cada estado q em Q:
      fecho_q <- fecho_lambda(in, {q})
      se (fecho_q & in.fin) != 0: out.fin |= {q}
      para cada símbolo s em Sigma:
          out.delta[q][s] <- fecho_lambda(in, move(in, fecho_q, s))
      out.delta[q][LAMBDA] <- 0
  ```
- **Exemplo (`exemplos/afnlambda_exemplo.json` — linguagem `a*b*`):**
  - **Antes (AFN-λ):**
    ```mermaid
    flowchart LR
        ini(["início"]) --> q0(("q0"))
        q0 -- "a" --> q0
        q0 -- "λ (&)" --> q1((("q1")))
        q1 -- "b" --> q1
    ```
  - **Depois (AFN sem λ — `q0` torna-se final e ganha transições diretas por `a` e `b` até `q1`):**
    ```mermaid
    flowchart LR
        ini(["início"]) --> q0((("q0")))
        q0 -- "a" --> q0
        q0 -- "a" --> q1((("q1")))
        q0 -- "b" --> q1
        q1 -- "b" --> q1
    ```

---

### 3.4 Item 3 — AFN → AFD (`src/conv.c` — P2)

- **Ideia:** **construção de subconjuntos** (*powerset construction*) gerando apenas os subconjuntos **alcançáveis** em largura (BFS). O estado inicial do AFD é `S₀ = E(ini)`. Para cada subconjunto `S` na fila e cada símbolo `a`, o destino é `U = E(move(S, a))`. Se `U = ∅` e for alcançado, cria-se o estado morto nomeado `"∅"`. Um subconjunto `S` é final no AFD se `S ∩ F_AFN ≠ ∅`.
- **Pseudocódigo:**
  ```text
  fila[0] <- fecho_lambda(in, in.ini); total <- 1
  para atual de 0 até total - 1:
      para cada símbolo s em Sigma:
          dest <- fecho_lambda(in, move(in, fila[atual], s))
          se dest não está em fila: cadastra(fila, dest)
          out.delta[atual][s] <- { indice(fila, dest) }
  ```
- **Exemplo (`exemplos/quadro_exemplo.json`):** de `Q0` com `a → {Q0, Q1}` e `Q1 --λ--> Q2`, a construção gera 3 subconjuntos alcançáveis:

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
  2. `afd_completa()`: se houver alguma transição indefinida `δ(q, s) = ∅`, adiciona um único estado sumidouro não-final (`"morto"`) com auto-laço em todos os símbolos;
  3. `marca_base()`: marca `dist[i][j] = 1` (`i < j`) para todo par em que exatamente um estado é final (distinguíveis pela palavra vazia `ε`);
  4. `propaga()`: repete até ponto fixo — se `dist[i][j] == 0` e existe símbolo `s` tal que `p = δ(i, s)` e `r = δ(j, s)` estão marcados como distinguíveis, marca `dist[i][j] = 1`;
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
- **Exemplo (`exemplos/min_6estados.json` — linguagem `a*ba*`, reduzindo 6 → 3 estados):**
  - Classes equivalentes: `{q0, q1}` (antes do `'b'`), `{q2, q3, q4}` (finais, após um `'b'`) e `q5` (morto, após segundo `'b'`).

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

- **Ideia:** para obter `L(Ā) = Σ* − L(A)`, é indispensável **completar o AFD antes** de inverter os estados finais. Caso contrário, palavras que caem em transições inexistentes continuariam rejeitadas tanto no autômato original quanto no complemento. Após `afd_completa()`, invertem-se os bits de `fin` dentro do universo de estados válidos com `conj_todos(out->n_est)`.
- **Pseudocódigo:**
  ```text
  out <- afd_completa(in)
  out.fin <- (~out.fin) & conj_todos(out.n_est)
  ```
- **Exemplo (`exemplos/complemento_incompleto.json` — aceita apenas `"ab"`):** ao completar, cria-se `morto`; ao inverter finais, `q0`, `q1` e `morto` tornam-se finais e `q2` deixa de ser final.

```mermaid
flowchart LR
    q0((("q0"))) -- "a" --> q1((("q1")))
    q0 -- "b" --> m((("morto")))
    q1 -- "b" --> q2(("q2"))
    q1 -- "a" --> m
    q2 -- "a,b" --> m
    m -- "a,b" --> m
```

---

### 3.7 Item 5 — Simulação e Teste de Palavras (`src/simula.c` — P4)

- **Ideia:** `aceita(a, palavra)` simula qualquer autômato (AFD, AFN ou AFN-λ) mantendo o **conjunto de estados ativos** como um `Conj` (bitset), sem necessidade de converter antes nem fazer *backtracking*:
  1. Conjunto inicial ativo: `atual = fecho_lambda(a, a->ini)`;
  2. Para cada caractere `c` da palavra: busca o índice do símbolo `s` (se `s < 0`, rejeita imediatamente) e atualiza `atual = fecho_lambda(a, avanca(a, atual, s))`;
  3. Ao fim da cadeia, aceita se e somente se `conj_intersecta(atual, a->fin)`.
- **Três modos de execução:**
  - **Palavras-teste do JSON (`testa_palavras_automato`):** valida automaticamente todas as cadeias em `"aceitas"` e `"rejeitadas"`, numa tabela `Palavra / Esperado / Obtido / ok` (`FALHOU` quando não bate; a palavra vazia aparece como `(vazia)`), seguida do placar `Resultado: 9/9 palavras-teste corretas.`;
  - **Modo terminal (`testa_terminal`):** laço interativo em que linha vazia, ou uma linha só com `&` ou `ε` (também `λ`), representa `ε`; símbolos fora do alfabeto geram aviso explícito e `:sair` (ou `EOF`) encerra;
  - **Modo arquivo (`testa_arquivo`):** lê uma palavra por linha (tratando `\r\n` e linhas longas; linha vazia, `&` ou `ε` sozinhos = `ε`, mostrada como `(vazia)`), imprime uma linha por palavra com `ACEITA`/`REJEITADA` em coluna (símbolo fora do alfabeto vira nota na mesma linha) e termina com `Total: 5 palavras · 3 aceitas · 2 rejeitadas`.

---

### 3.8 Itens 6, 7 e 8 — União, Interseção e Subtração (`src/produto.c` — P4)

- **Ideia:** as três operações binárias sobre AFDs compartilham a mesma construção de **produto cartesiano alcançável** (`produto_base()`), parametrizada apenas pelo critério de estado final (`enum Modo { UNIAO, INTERSECAO, SUBTRACAO }`):
  1. **Unificação de alfabetos (`unifica_alfabetos` + `remapeia`):** constrói `Σ = Σ_A ∪ Σ_B` e alinha as colunas de transição de `A` e `B`;
  2. **Completude (`afd_completa`):** completa `A` e `B` sobre `Σ` (símbolos ausentes no alfabeto original de um autômato levam ao seu estado morto);
  3. **Busca em largura de pares alcançáveis (`percorre_pares`):** parte de `(q0_A, q0_B)` e expande `δ((p, q), s) = (δ_A(p, s), δ_B(q, s))`.
  4. **Regra de estado final (`par_final`):**
     - **União (A ∪ B):** `p ∈ F_A ∨ q ∈ F_B`
     - **Interseção (A ∩ B):** `p ∈ F_A ∧ q ∈ F_B`
     - **Subtração (A − B = A ∩ B̄):** `p ∈ F_A ∧ q ∉ F_B`
- **Exemplo (`exemplos/op_a.json` = nº par de `'a'`; `exemplos/op_b.json` = termina em `'b'`):**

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
  - **Subtração (A − B):** `{par,nao_b}`

---

### 3.9 Item 10 — Exportação (`.json`, `.dot`, `.jff`) (`src/exporta.c` — P1)

O usuário digita só o nome do arquivo: ele é gravado na pasta `output/` (criada automaticamente; nomes com `/` são recusados). O formato de saída é escolhido pela extensão:
- **`.json` (`auto_salva_json_com_testes`):** formato principal do professor, escapando caracteres especiais (`"`, `\`, `\n`, `\r`, `\t`) e preservando o nome do autômato e o bloco `"palavras-teste"` (garantindo *round-trip* exato ao reimportar com `auto_le_arquivo`);
- **`.dot` (`auto_salva_dot`):** grafo direcionado para o **Graphviz** (`rankdir=LR`, `doublecircle` para estados finais, setas de entrada para iniciais e rótulos agrupados `a,b` ou `λ`);
- **`.jff` (`auto_salva_jff`):** XML compatível com o **JFLAP**, posicionando estados em grade (`100 + 150*(q%6)`, `100 + 150*(q/6)`) para visualização imediata. Caso o autômato possua múltiplos estados iniciais, orienta o usuário a aplicar o Item 1 antes de exportar para o JFLAP.

---

## 4. Estratégia de Testes e Garantia de Qualidade

A verificação do projeto combina quatro camadas automatizadas executadas por `make test`:

1. **Oráculo de equivalência por força bruta (`tests/equiv.c` e binário `bin/equiv` — P3):**
   - Enumera recursivamente todas as palavras de comprimento `0 … N` (`N = 8` por padrão, com trava de segurança em `|Σ|^N ≤ 5 × 10⁶`) sobre a união dos alfabetos de dois autômatos e verifica se `aceita(res, w) == pred(aceita(a, w), aceita(b, w))`.
   - Valida automaticamente equivalência de conversões e minimização (`equivalentes`), complemento (`propriedade_complemento`), união (`propriedade_uniao`), interseção (`propriedade_intersecao`) e subtração (`propriedade_subtracao`), devolvendo a **menor palavra contraexemplo** caso haja divergência.
   - Em arquivos `.json`, realiza validação cruzada com as listas `"aceitas"` e `"rejeitadas"` de `"palavras-teste"` (`equivalentes_com_testes`), distinguindo autômatos diferentes (exit code `1`) de palavra-teste inconsistente no JSON (exit code `3`).
2. **Testes unitários por módulo e catálogo de exemplos (`tests/test_*.c`):**
   - 11 executáveis de teste cobrindo todos os módulos (`test_automato`, `test_io`, `test_exporta`, `test_multi_ini`, `test_afnlambda`, `test_afn_para_afd`, `test_minimiza`, `test_simula`, `test_produto`, `test_equiv`, `test_exemplos`) e casos extremos (ciclos de λ, palavra vazia ε, linguagem vazia, AFD incompleto no complemento, limite de 256 estados / 32 símbolos e o primeiro valor acima deles, AFN→AFD de 128 e 256 estados, produto de 72 e 255 pares, alfabetos distintos no produto), além de `tests/test_formato.sh` (descrição, `estado-inicial`, λ/ε, palavras-teste na raiz e alinhamento da tabela com `∅`).
3. **Fluxo integrado ponta a ponta (`tests/fluxo.sh`, `tests/test_menu.sh`, `tests/test_simula_modes.sh`):**
   - Exercita o binário `bin/lfa` via `stdin` encadeando todas as opções do menu, exportando para `.json`, reimportando e comprovando a equivalência com `bin/equiv`.
4. **Sanitizers, análise estática e *fuzzing* (`Makefile` + `tests/fuzz_parser.sh`):**
   - Alvos `make test-asan` (GCC AddressSanitizer + UBSan), `make test-o2` (`-O2`), `make test-clang` (Clang `-Wshadow -Wconversion` + ASan/UBSan), `make test-msan` (Clang MemorySanitizer) e `make valgrind`, além de *fuzzing* de mutação de bytes e truncamento sobre o parser `.json`.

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
Ao executar `./bin/lfa`, o programa exibe o menu principal mantendo uma lista de até 32 autômatos em memória (a primeira linha diz quantos há):
```text
========================= LFA_AFs =========================
 Em memória: 2 autômatos (L para listar)

 1) Carregar autômato (.json)      6) União           (2 AFDs)
 2) Vários iniciais -> AFN-λ       7) Interseção      (2 AFDs)
 3) AFN-λ -> AFN                   8) Subtração A-B   (2 AFDs)
 4) AFN -> AFD                     9) Complemento     (1 AFD)
 5) Minimizar AFD                  T) Testar palavras
 M) Mostrar autômato               P) Palavras-teste do JSON
 E) Exportar (.json/.dot/.jff)     L) Listar autômatos
 0) Sair
```
A opção 1 lista os `.json` de `exemplos/` numerados (ou aceita um caminho). Cada operação mostra a lista em colunas (nome, descrição, tipo · estados) e pede o autômato, ou `Primeiro autômato (A)` e `Segundo autômato (B)`; com um único autômato em memória ele é usado direto. O teste de palavras pelo terminal usa um cabeçalho único e o prompt `> `, com a resposta em coluna e um total ao sair.

Utilitários de linha de comando:
- `./bin/lfa --mostra exemplos/quadro_exemplo.json`: imprime a tabela de transição de todos os autômatos do arquivo;
- `./bin/equiv exemplos/varios_automatos.json afn_exemplo afd_par_a 8`: compara dois autômatos por força bruta até tamanho 8 e valida suas `palavras-teste`.

---

## 6. Limitações e Trabalho Futuro

1. **Limite de 256 estados (`MAX_EST = 256`) e 32 símbolos (`MAX_SIM = 32`):** decorrente do tamanho fixo do bitset `Conj` (4 palavras de 64 bits) e da ausência de `malloc`. Caso a construção de subconjuntos (`2^n`), o produto cartesiano (`|Q_A| × |Q_B|`) ou o complemento com estado morto exceda 256 estados, a operação avisa o usuário e aborta com segurança. Aumentar o limite é só mudar `MAX_EST` (o bitset cresce junto), ao custo de memória (~280 KB por autômato hoje).
2. **Símbolos de 1 byte ASCII visível:** cada símbolo do alfabeto é representado por 1 `char` ASCII visível (exceto `'&'` e `'#'`). Suporte a símbolos multi-caractere ou UTF-8 completo exigiria tabela de símbolos por string.
3. **Complexidade da minimização:** o algoritmo de preenchimento de tabela executa em `O(n³ |Σ|)` no pior caso (cerca de 0,2 s no pior caso testado, um contador de 256 estados sobre 32 símbolos; instantâneo nos exemplos normais). Para autômatos com milhares de estados, o algoritmo de Hopcroft (`O(|Σ| n log n)`) seria uma evolução natural.

---

## 7. Divisão de Trabalho

Todos os integrantes participaram da definição do contrato de interfaces, casos extremos e revisão cruzada em anel (`P1 -> P2 -> P3 -> P4 -> P1`), conforme registrado nas issues e Pull Requests do repositório:

| Integrante | Papel | Módulos e Entregas Principais | Issues | Pull Requests |
|---|---|---|---|---|
| **João Siqueira** (`@JohnPss`) | P1 (Líder) | Núcleo `automato.c`, parser `.json` (`io.c`), Item 1 (`multi_ini_para_afnlambda`), Item 10 (`exporta.c`), menu (`main.c`), CI e sanitizers | #1–#7, #18, #19, #24, #25, #44 | #31–#35, #40, #41, #45–#47, #49, #56 |
| **Igor Peixoto** (`@peixotoigor`) | P2 | Item 2 (`fecho_lambda`, `afnlambda_para_afn`), Item 3 (`afn_para_afd`), suíte de testes e fluxo ponta a ponta (`fluxo.sh`) | #8, #9, #10, #22, #23, #26 | #36, #54, #55 |
| **João Vitor Lobato** (`@joaovitor3105`) | P3 | `afd_completa`, `afd_remove_inalcancaveis`, Item 4 (`afd_minimiza`), Item 9 (`afd_complemento`) e oráculo por força bruta (`tests/equiv.c`, `bin/equiv`) | #11, #12, #13, #21 | #38, #42, #43, #48 |
| **Lucas Roseno** (`@Lucas-Roseno`) | P4 | Item 5 (`aceita`, modos terminal, arquivo e palavras-teste em `simula.c`), Itens 6–8 (`produto.c`) e catálogo de exemplos (`exemplos/`) | #14–#17, #20 | #39, #51–#53 |

---

## 8. Referências

1. HOPCROFT, J. E.; MOTWANI, R.; ULLMAN, J. D. *Introdução à Teoria de Autômatos, Linguagens e Computação*. 2ª ed. Rio de Janeiro: Campus / Elsevier, 2002.
2. SIPSER, M. *Introdução à Teoria da Computação*. 2ª ed. São Paulo: Cengage Learning, 2007.
3. MENEZES, P. B. *Linguagens Formais e Autômatos*. 6ª ed. Porto Alegre: Bookman, 2010.
4. Notas de aula e especificação de requisitos em quadro da disciplina de Linguagens Formais e Autômatos — CEFET (`docs/enunciado-quadro.png`).
