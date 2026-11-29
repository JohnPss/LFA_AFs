# LFA_AFs — Manipulador de Autômatos Finitos em C puro

Trabalho de Linguagens Formais e Autômatos (CEFET). Equipe de 4 pessoas, C99 puro, sem bibliotecas externas.

## Funcionalidades (requisitos do enunciado — ver `docs/enunciado-quadro.png`)

| # | Funcionalidade | Módulo | Status |
|---|---|---|---|
| 1 | AFN de múltiplos estados iniciais → AFN-λ | `src/conv.c` | ✅ |
| 2 | AFN-λ → AFN | `src/conv.c` | ✅ |
| 3 | AFN → AFD | `src/conv.c` | ✅ |
| 4 | Minimizar AFD | `src/minimiza.c` | ✅ |
| 5 | Testar palavras (terminal, palavras-teste e arquivo .txt) | `src/simula.c` | ✅ |
| 6 | União de autômatos (AFD-2) | `src/produto.c` | ✅ |
| 7 | Interseção (AFD-2) | `src/produto.c` | ✅ |
| 8 | Subtração (AFD-2) | `src/produto.c` | ✅ |
| 9 | Complemento (AFD-1) | `src/minimiza.c` | ✅ |
| 10 | Exportar AFs (.json, .dot, .jff) para `output/` | `src/exporta.c` | ✅ |

## Compilar e testar
```
make          # gera bin/lfa e bin/equiv (-std=c99 -Wall -Wextra -pedantic -Werror)
make test     # roda tests/run_tests.sh (testes em C, oraculo e menu)
make asan     # build com AddressSanitizer/UBSan
make valgrind # verifica vazamentos
```

### Oráculo de equivalência por força bruta (`bin/equiv`)
Compara dois autômatos testando todas as palavras de tamanho `0..N` (`N = 8` por padrão, abortando se $|\Sigma|^N > 5$ milhões) sobre a união dos alfabetos, além de validar e cruzar as `"palavras-teste"` declaradas em arquivos `.json`:
```sh
bin/equiv orig.json min.json [N]                        # compara dois arquivos .json (1o automato de cada)
bin/equiv arq.json:automato1 arq.json:automato2 [N]     # seleciona autômato pelo nome no JSON
bin/equiv exemplos/varios_automatos.json afn_exemplo afd_par_a [N]  # dois autômatos do mesmo JSON
```
- Sai com código `0` se equivalentes, `1` se encontrar contraexemplo (imprimindo a menor palavra que difere), `2` em caso de erro/limite excedido ou `3` se uma palavra-teste do JSON for inconsistente.
- Nos testes em C (`#include "equiv.h"`), estão disponíveis `equivalentes()`, `equivalentes_com_testes()`, `propriedade_uniao()`, `propriedade_intersecao()`, `propriedade_subtracao()` e `propriedade_complemento()`.

## Formato de arquivo de entrada (JSON — único formato de autômato)

O formato de entrada do programa (o único aceito para autômatos), definido conforme especificação do professor (ver `docs/enunciado-quadro.png`), é em **JSON** e permite descrever **múltiplos autômatos** em um único arquivo:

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
  "automato2": {
    "alfabeto": ["0","1"],
    "estados": ["A","B"],
    "estados-finais": ["B"],
    "estados-iniciais": ["A"],
    "transicoes": [
      ["A","B","1"],
      ["B","B","0"]
    ]
  }
}
```

### Regras do formato JSON
- **Múltiplos autômatos por arquivo:** cada chave no objeto raiz representa um autômato independente (`"automato1"`, `"automato2"`, etc., com até 63 caracteres). Ao carregar no menu, todos os autômatos do arquivo entram na lista do programa (`auto_le` lê o primeiro autômato do arquivo após validar o JSON inteiro).
- **Transições com símbolo por último:** cada transição é definida como `[origem, DESTINO, simbolo]` (com o símbolo obrigatoriamente por último). Exemplo: `["Q0","Q1","a"]`.
- **Transição lambda (λ):** representada pelo caractere `'&'` (padrão, usado também na exportação). Também são aceitos `"λ"` e `"ε"` como símbolo vazio, equivalentes a `"&"`. Exemplo: `["Q1","Q2","&"]` = `["Q1","Q2","λ"]`.
- **Símbolos:** cada símbolo do alfabeto deve possuir exatamente 1 caractere visível ASCII (sem espaços, caracteres de controle, `'#'` ou `'&'`; `λ`/`ε` também não podem ser símbolos; máximo **32 símbolos**).
- **Múltiplos estados iniciais:** a chave `"estados-iniciais"` aceita um ou mais estados (item 1 do trabalho).
- **Estado inicial singular:** `"estado-inicial": "Q0"` (string) é aceito no lugar de `"estados-iniciais": ["Q0"]` (formato usado pelo colega). Usar as duas chaves no mesmo autômato é **erro** (`use 'estados-iniciais' ou 'estado-inicial', nao os dois no mesmo automato`), para não haver dúvida sobre quais são os iniciais. A exportação sempre escreve o plural `"estados-iniciais"`.
- **Descrição (opcional):** `"descricao": "Palavras que terminam com b"` (string) é o nome legível do autômato. Aparece na coluna de descrição da listagem do menu (`   0  automato1  Palavras que terminam com b  AFD · 2 estados`), no cabeçalho de `M`, da carga e de cada resultado (`[0] automato1 — Palavras que terminam com b`), na linha `Descrição:` do `--mostra` e é preservada na exportação: `"descricao"` no `.json`, título (`label`) no `.dot` e comentário XML no `.jff`. Resultados de operações recebem uma descrição gerada, por exemplo `União de X e Y`, `AFD de X`, `AFD mínimo de X`, `Complemento de X`, `Subtração X - Y` (X/Y = descrição da entrada, ou o nome dela quando não há descrição). Descrições acima de 127 bytes são cortadas sem partir caracteres UTF-8, e quebras de linha/tabulações (`\n`, `\r`, `\t`) viram espaço para a listagem ficar em uma linha.
- **Ordem das chaves:** a ordem das chaves dentro do objeto de cada autômato não importa.
- **Chaves duplicadas:** nomes de autômatos repetidos na raiz, chaves repetidas no autômato (`alfabeto`, `estados`, `estados-iniciais`/`estado-inicial`, `estados-finais`, `transicoes`, `palavras-teste`, `descricao`) ou em `palavras-teste` (`aceitas`, `rejeitadas`) geram erro com linha.
- **Notação de conjuntos:** no quadro do professor os conjuntos foram grafados com `{ }`. O parser aceita tanto listas JSON padrão com `[ ]` quanto `{ }` contendo apenas strings.
- **Palavras-teste (opcional):** o bloco `"palavras-teste"` contém as listas `"aceitas"` e `"rejeitadas"` (até 64 palavras por lista, cada uma com até 127 caracteres; exceder esses limites gera erro com linha). Ele pode ficar:
  - **dentro** do objeto do autômato (como nos exemplos acima); ou
  - **fora**, no nível raiz ao lado de `"automato1"`, como na foto do quadro (`docs/input-format.jpeg`). **Regra:** um `"palavras-teste"` na raiz vale para o **autômato imediatamente anterior** no arquivo. É erro se não houver autômato antes dele ou se esse autômato já tiver palavras-teste (dentro do objeto ou em outro bloco na raiz). Por isso nenhum autômato pode se chamar `"palavras-teste"`. Exemplo: `exemplos/quadro_professor.json`:
    ```json
    {
      "automato1": { "alfabeto": {"a","b"}, "estados": {"Q0","Q1","Q2"}, "...": "..." },
      "palavras-teste": { "aceitas": ["abab","ab"], "rejeitadas": ["abb","bbb"] },
      "automato2": { "...": "..." }
    }
    ```
- **Validação e limites sem truncamento:** estados devem ter de 1 a 31 caracteres visíveis (sem espaços, controle ou `'#'`; máximo **256 estados**), até 16384 transições e até 64 autômatos por arquivo, e tokens JSON até 511 caracteres; nomes longos na declaração ou nas transições geram erro com número da linha em vez de truncar. Passar dos limites gera erro limpo (`mais de 256 estados`, `mais de 32 símbolos`).
- **Escape na exportação:** `auto_salva_json` e `auto_salva_json_com_testes` escapam `"` e `\` (além de `\n`, `\r`, `\t`) em nomes de estados, símbolos e palavras-teste, preservando o round-trip.

### Arquivos `.txt`: só listas de palavras

Autômatos **só** são lidos de `.json`: qualquer outra extensão é recusada com `arquivo: formato não suportado`. O `.txt` fica reservado para **listas de palavras** a testar (opção `T` → `a`): uma palavra por linha; a linha vazia, ou uma linha só com `&` ou `ε` (ou `λ`), é a palavra vazia (ex.: `exemplos/palavras.txt`).

Para conferir um arquivo: `bin/lfa --mostra exemplos/quadro_exemplo.json`, `bin/lfa --mostra exemplos/varios_automatos.json` ou `bin/lfa --mostra exemplos/conjuntos_chaves.json`.

## Catálogo de exemplos e gabaritos (#20)

Todos os autômatos estão em `.json` (JSON não permite comentários: a linguagem de cada um está descrita nesta tabela e nas suas `"palavras-teste"`, copiadas do gabarito manual e conferidas com `aceita()`). Para cada arquivo de `exemplos/`, há um gabarito manual homônimo em `tests/casos/esperados/`; `<epsilon>` representa a palavra vazia e `a{1100}` representa 1100 letras `a`. `make test` executa `tests/test_exemplos.c`, que carrega todos os autômatos e compara os gabaritos com `aceita()`.

| Tipo | Arquivos em `exemplos/` | Linguagem ou propósito |
|---|---|---|
| AFN | `afn_exemplo.json`, `afn_contem_aba.json` | Termina em `ab`; contém a substring `aba` com escolhas não determinísticas. |
| AFN-λ | `afnlambda_exemplo.json`, `afnlambda_cadeia.json`, `afnlambda_ciclo.json` | `a*b*`; `(ab)* ∪ (ba)*`; exatamente `ab` com ciclo de λ. |
| Múltiplos iniciais | `multi_inicial.json`, `multi_inicial_01.json` | Começa com `a` ou termina com `b`; começa com `0` ou termina com `1`. |
| AFD completo | `afd_par_a.json`, `afd_nao_minimo.json` | Quantidade par de `a`; o segundo tem estados equivalentes alcançáveis. |
| AFD incompleto | `afd_incompleto.json`, `complemento_incompleto.json` | Exatamente `a`; exatamente `ab` (também usado no teste do complemento). |
| Minimização | `min_6estados.json`, `min_hopcroft.json` | `a*ba*` com 6 estados; exemplo clássico de 8 estados com inalcançável e equivalentes. |
| Operações binárias | `op_a.json`, `op_b.json`, `op_c.json` | Paridade de `a`; termina em `b`; contém `c` (alfabeto `{b,c}`). Os três também estão em `operacoes.json`. |
| JSON | `varios_automatos.json`, `quadro_exemplo.json`, `conjuntos_chaves.json`, `catalogo.json`, `operacoes.json` | Múltiplos autômatos, AFN-λ, notação com `{ }`, categorias com palavras-teste e par de AFDs com alfabetos distintos. |
| Variações de formato | `quadro_professor.json`, `com_descricao.json`, `estado_inicial_singular.json` | Cópia da foto do quadro (`{ }` e `"palavras-teste"` fora do autômato); `"descricao"` (com aspas e UTF-8; o 2º, `a(a|b)*a`, gera estado `∅` na opção 4); `"estado-inicial"` singular com λ escrita como `"λ"`, `"ε"` e `"&"` (`a*b*` e palavras terminadas em `1`). |
| Limites | `grande_100_estados.json` | 100 estados e 20 símbolos (acima dos limites antigos de 64/16): quantidade de `a` múltipla de 100. |
| Palavras | `palavras.txt`, `palavras_afn.txt`, `palavras_afd.txt` | Arquivos de entrada para teste; incluem ε, símbolo inválido e, em `palavras_afn.txt`, uma palavra de 1100 caracteres. |

Os gabaritos foram escritos a partir das linguagens descritas acima. O teste verifica também as `palavras-teste` embutidas nos arquivos JSON. Para conferir um arquivo manualmente: `bin/lfa --mostra exemplos/catalogo.json` e `bin/lfa --mostra exemplos/operacoes.json`.

### Como adicionar um caso novo (#22)

1. Crie o arquivo `.json` em `exemplos/` (de preferência com `"palavras-teste"`) e descreva a linguagem na tabela acima.
2. Crie o gabarito homônimo em `tests/casos/esperados/<nome>.esperado` (sem a extensão do arquivo de origem). Formato: uma linha `ACEITA`/`REJEITADA` por palavra testada; `<epsilon>` para a palavra vazia. Se o arquivo tiver mais de um autômato (`.json`), separe cada bloco com uma linha `@ <nome-do-automato>` antes das palavras dele (use `@ -` quando só houver um autômato, como em `op_a.esperado` acima).
3. Adicione o caminho do arquivo ao vetor `arquivos[]` em `tests/test_exemplos.c`.
4. Rode `make test`: `tests/test_exemplos.c` carrega o arquivo, roda `aceita()` para cada palavra do gabarito e falha (saída ≠ 0) se alguma não bater. `tests/run_tests.sh` já propaga essa falha para `make test`.
5. Se o caso cobrir uma operação específica (conversão, minimização, produto…), prefira também um teste dedicado em `tests/test_<modulo>.c` usando o oráculo por força bruta (`tests/equiv.h`, issue #21) — o gabarito escrito à mão cobre a leitura/simulação, o oráculo cobre a propriedade matemática da operação.

## Usar (menu)
`bin/lfa` abre o menu. Ele guarda uma **lista de autômatos**: os carregados (a opção 1 carrega todos os autômatos presentes no arquivo) e os gerados pelas operações. A primeira linha do menu diz o que está em memória. Cada operação mostra a lista e pede o índice do autômato (ou `Primeiro autômato (A)` e `Segundo autômato (B)` nas operações 6–8); com um único autômato em memória ele é usado direto. O resultado entra no fim da lista, a tabela é impressa e o menu oferece exportar.
```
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
- A opção 1 lista os `.json` de `exemplos/` numerados (ordem alfabética): digite o número, `0` para informar outro caminho, ou o caminho direto.
- A listagem mostra nome, descrição e tipo · estados em colunas (até 80 colunas; textos longos são cortados com `…`), por exemplo `   3  afn_para_afd([2])  AFD de multi_inicial  AFD · 5 estados`.
- Se uma operação exige AFD (5 a 9) e o autômato escolhido não é, o menu avisa logo e sugere a conversão (opção 4; ou 3 e 4 para AFN-λ; ou 2, 3 e 4 com vários iniciais). A opção 2 num autômato que já tem um único inicial só avisa (`nada a converter`).
- Nos resultados de união, interseção e subtração os estados-par aparecem como `(p,q)`, também no `.json` exportado (que reabre normalmente).
- A opção `P` (ou a subopção `p` dentro de `T) Testar palavras`) executa as palavras-teste (`aceitas` e `rejeitadas`) do autômato numa tabela `Palavra / Esperado / Obtido / ok`.
- Em `T` → `t`, um cabeçalho curto mostra o autômato e o alfabeto; digite uma palavra por vez no prompt `> `. A resposta sai logo abaixo, com a palavra e `ACEITA`/`REJEITADA` em coluna; Enter, `&` ou `ε` sozinhos (também `λ`) testam a palavra vazia e `:sair` volta ao menu (com o total). Um símbolo fora do alfabeto rejeita a palavra e aparece como nota na mesma linha.
- Em `T` → `a`, informe um arquivo com uma palavra por linha (linha vazia, `&` ou `ε` sozinhos = ε, mostrada como `(vazia)`); sai uma linha por palavra e o total `Total: 5 palavras · 3 aceitas · 2 rejeitadas`. O exemplo `exemplos/palavras.txt`, usado com `exemplos/afn_exemplo.json`, resulta em **3 aceitas e 2 rejeitadas**; o gabarito está em `tests/casos/palavras.esperado`.
- Nos dois modos, palavras acima de 1023 caracteres são cortadas (nota `(cortada em 1023 caracteres)`); o restante da linha é descartado antes da próxima leitura.
- Ao exportar, digite só o nome do arquivo: ele é salvo na pasta **`output/`** (criada automaticamente; está no `.gitignore`). O formato sai da extensão: `.json` (reimportável), `.dot` (Graphviz) ou `.jff` (JFLAP). Nomes com `/` são recusados. A variável de ambiente `LFA_SAIDA` troca a pasta (os testes usam `bin/saida_menu`).
- Entrada inválida só gera um aviso. Ctrl-D encerra.

Exemplo sem digitar nada: `printf '1\nexemplos/quadro_exemplo.json\n4\nn\n0\n' | bin/lfa` (com a entrada redirecionada, o programa repete cada linha lida depois do prompt, para a saída ficar legível).

## Base do produto cartesiano (#16)

`exemplos/op_a.json` e `exemplos/op_b.json` são dois AFDs sobre `{a,b}` para exercitar o produto. A base une os alfabetos na ordem de A seguida dos símbolos novos de B, completa transições ausentes com estado morto e percorre apenas pares alcançáveis. Se o alfabeto comum exceder 32 símbolos ou o produto exceder 256 estados alcançáveis, a operação retorna erro.

## Decisões de projeto
- Um único tipo `Automato` para AFD/AFN/AFN-λ; λ é a coluna extra `LAMBDA` de `delta`.
- Sem `malloc`: vetores de tamanho fixo (`MAX_EST = 256`, `MAX_SIM = 32`). Um `Automato` ocupa ~280 KB; as funções guardam suas cópias de trabalho em variáveis `static`, fora da pilha.
- Conjunto de estados = bitset de 4 palavras de 64 bits (`Conj`, 256 bits), manipulado por `conj_uniao`, `conj_inter`, `conj_menos`, `conj_igual`, `conj_poe`, `CONJ_TEM`, `CONJ_CADA` (percorre só os bits ligados).
- Limites derivados: AFN→AFD, produto e complemento (com estado morto) param com erro limpo ao passar de 256 estados; o menu guarda até 32 autômatos (um arquivo com mais autômatos do que as vagas livres é recusado com `o arquivo tem mais autômatos do que o espaço livre em memória (N vagas)`); `--mostra` lê até 64 por arquivo.
- A tabela mede a largura das colunas em caracteres (não bytes), então nomes UTF-8 como `∅` ficam alinhados.

## Equipe
| Papel | Pessoa | Responsabilidade | Issues | Revisa PRs de |
|---|---|---|---|---|
| P1 (líder) | @JohnPss | núcleo, parser JSON, item 1, item 10, menu, integração | #2–#7, #18, #19, #24, #30 | P2 |
| P2 | @peixotoigor | itens 2 e 3 (fecho-λ, AFN-λ→AFN, AFN→AFD) | #8, #9, #10, #22, #26 | P3 |
| P3 | @joaovitor3105 | itens 4 e 9 (minimização, complemento) + oráculo de equivalência | #11, #12, #13, #21 | P4 |
| P4 | @Lucas-Roseno | itens 5 a 8 (testar palavras, união, interseção, subtração) | #14–#17, #20 | P1 |

Issues compartilhadas por todos: #4 (aprovar formato), #23, #25, #27, #28, #29. O `.github/CODEOWNERS` pede a revisão do anel automaticamente.

## Organização do time
- Relatório técnico: [`docs/relatorio.md`](docs/relatorio.md)
- Plano completo: [`docs/PLANO.md`](docs/PLANO.md)
- Como contribuir (branches, commits, PRs, revisão): [`CONTRIBUTING.md`](CONTRIBUTING.md)
- Quadro Kanban: aba **Projects** do repositório · Issues por milestone M0–M4.
