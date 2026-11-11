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
| 10 | Exportar AFs (.json, .txt, .dot, .jff) | `src/exporta.c` | ✅ |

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
bin/equiv orig.txt min.txt [N]                          # compara dois arquivos (.txt ou .json)
bin/equiv arq.json:automato1 arq.json:automato2 [N]     # seleciona autômato pelo nome no JSON
bin/equiv exemplos/varios_automatos.json afn_exemplo afd_par_a [N]  # dois autômatos do mesmo JSON
```
- Sai com código `0` se equivalentes, `1` se encontrar contraexemplo (imprimindo a menor palavra que difere), `2` em caso de erro/limite excedido ou `3` se uma palavra-teste do JSON for inconsistente.
- Nos testes em C (`#include "equiv.h"`), estão disponíveis `equivalentes()`, `equivalentes_com_testes()`, `propriedade_uniao()`, `propriedade_intersecao()`, `propriedade_subtracao()` e `propriedade_complemento()`.

## Formato de arquivo de entrada (JSON — formato principal)

O formato padrão de entrada do programa, definido conforme especificação do professor (ver `docs/enunciado-quadro.png`), é em **JSON** e permite descrever **múltiplos autômatos** em um único arquivo:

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
- **Transição lambda (λ):** representada pelo caractere `'&'`. Exemplo: `["Q1","Q2","&"]`.
- **Símbolos:** cada símbolo do alfabeto deve possuir exatamente 1 caractere visível ASCII (sem espaços, caracteres de controle, `'#'` ou `'&'`; máximo 16 símbolos).
- **Múltiplos estados iniciais:** a chave `"estados-iniciais"` aceita um ou mais estados (item 1 do trabalho).
- **Ordem das chaves:** a ordem das chaves dentro do objeto de cada autômato não importa.
- **Chaves duplicadas:** nomes de autômatos repetidos na raiz, chaves repetidas no autômato (`alfabeto`, `estados`, `estados-iniciais`, `estados-finais`, `transicoes`, `palavras-teste`) ou em `palavras-teste` (`aceitas`, `rejeitadas`) geram erro com linha.
- **Notação de conjuntos:** no quadro do professor os conjuntos foram grafados com `{ }`. O parser aceita tanto listas JSON padrão com `[ ]` quanto `{ }` contendo apenas strings.
- **Palavras-teste (opcional):** o bloco `"palavras-teste"` fica dentro de cada autômato e é opcional. Se presente, contém as listas `"aceitas"` e `"rejeitadas"` (até 64 palavras por lista, cada uma com até 127 caracteres; exceder esses limites gera erro com linha).
- **Validação e limites sem truncamento:** estados devem ter de 1 a 31 caracteres visíveis (sem espaços, controle ou `'#'`; máximo 64 estados) e tokens JSON até 511 caracteres; nomes longos na declaração ou nas transições geram erro com número da linha em vez de truncar.
- **Escape na exportação:** `auto_salva_json` e `auto_salva_json_com_testes` escapam `"` e `\` (além de `\n`, `\r`, `\t`) em nomes de estados, símbolos e palavras-teste, preservando o round-trip.

### Formato `.txt` (legado)

O formato em texto plano (`.txt`) continua aceito como formato legado para retrocompatibilidade. O programa seleciona o parser pela extensão do arquivo (`.json` ativa o parser novo e principal; `.txt` ativa o parser legado):

```
# comentário
alfabeto: a b
estados: q0 q1 q2
iniciais: q0            # pode haver vários (item 1)
finais: q2
transicoes:
q0 a q0 q1              # origem símbolo destino [destino ...]
q0 & q2                 # '&' = transição lambda (λ)
```
Regras do formato legado (qualquer violação mostra `arquivo:linha: mensagem` e o arquivo é recusado):
- As 5 linhas de cabeçalho são obrigatórias e nesta ordem: `alfabeto`, `estados`, `iniciais`, `finais`, `transicoes`.
- Símbolos têm 1 caractere; `&` (lambda) e `#` (comentário) não podem ser símbolos; máximo 16.
- Estados têm nomes distintos, sem espaço, com até 31 caracteres; máximo 64.
- Pelo menos 1 estado inicial; `finais:` pode ficar vazio (linguagem vazia).
- Transições no formato `origem simbolo destino1 [destino2 ...]`.
- Transição repetida é aceita (não muda nada); finais de linha do Windows (CRLF) são aceitos.

Para conferir um arquivo: `bin/lfa --mostra exemplos/quadro_exemplo.json`, `bin/lfa --mostra exemplos/varios_automatos.json` ou `bin/lfa --mostra exemplos/conjuntos_chaves.json` (ou `.txt` legado, como `exemplos/afn_exemplo.txt`).

## Catálogo de exemplos e gabaritos (#20)

Os arquivos `.txt` de autômatos descrevem a linguagem em comentários `#`. JSON não permite esses comentários; suas linguagens estão descritas nesta tabela e nas chaves dos autômatos. Para cada arquivo de `exemplos/`, há um gabarito manual homônimo em `tests/casos/esperados/`; `<epsilon>` representa a palavra vazia e `a{1100}` representa 1100 letras `a`. `make test` executa `tests/test_exemplos.c`, que carrega todos os autômatos e compara os gabaritos com `aceita()`.

| Tipo | Arquivos em `exemplos/` | Linguagem ou propósito |
|---|---|---|
| AFN | `afn_exemplo.txt`, `afn_contem_aba.txt` | Termina em `ab`; contém a substring `aba` com escolhas não determinísticas. |
| AFN-λ | `afnlambda_exemplo.txt`, `afnlambda_cadeia.txt`, `afnlambda_ciclo.txt` | `a*b*`; `(ab)* ∪ (ba)*`; exatamente `ab` com ciclo de λ. |
| Múltiplos iniciais | `multi_inicial.txt`, `multi_inicial_01.txt` | Começa com `a` ou termina com `b`; começa com `0` ou termina com `1`. |
| AFD completo | `afd_par_a.txt`, `afd_nao_minimo.txt` | Quantidade par de `a`; o segundo tem estados equivalentes alcançáveis. |
| AFD incompleto | `afd_incompleto.txt`, `complemento_incompleto.txt` | Exatamente `a`; exatamente `ab` (também usado no teste do complemento). |
| Minimização | `min_6estados.txt`, `min_hopcroft.txt` | `a*ba*` com 6 estados; exemplo clássico de 8 estados com inalcançável e equivalentes. |
| Operações binárias | `op_a.txt`, `op_b.txt`, `op_c.txt` | Paridade de `a`; termina em `b`; contém `c` (alfabeto `{b,c}`). Os três também estão em `operacoes.json`. |
| JSON | `varios_automatos.json`, `quadro_exemplo.json`, `conjuntos_chaves.json`, `catalogo.json`, `operacoes.json` | Múltiplos autômatos, AFN-λ, notação com `{ }`, categorias com palavras-teste e par de AFDs com alfabetos distintos. |
| Palavras | `palavras.txt`, `palavras_afn.txt`, `palavras_afd.txt` | Arquivos de entrada para teste; incluem ε, símbolo inválido e, em `palavras_afn.txt`, uma palavra de 1100 caracteres. |

Os gabaritos foram escritos a partir das linguagens descritas acima. O teste verifica também as `palavras-teste` embutidas nos arquivos JSON. Para conferir um arquivo manualmente: `bin/lfa --mostra exemplos/catalogo.json` e `bin/lfa --mostra exemplos/operacoes.json`.

### Como adicionar um caso novo (#22)

1. Crie o arquivo em `exemplos/` (`.txt` ou `.json`) e, se for `.txt`, descreva a linguagem num comentário `#` no topo.
2. Crie o gabarito homônimo em `tests/casos/esperados/<nome>.esperado` (sem a extensão do arquivo de origem). Formato: uma linha `ACEITA`/`REJEITADA` por palavra testada; `<epsilon>` para a palavra vazia. Se o arquivo tiver mais de um autômato (`.json`), separe cada bloco com uma linha `@ <nome-do-automato>` antes das palavras dele (use `@ -` quando só houver um autômato, como em `op_a.esperado` acima).
3. Adicione o caminho do arquivo ao vetor `arquivos[]` em `tests/test_exemplos.c`.
4. Rode `make test`: `tests/test_exemplos.c` carrega o arquivo, roda `aceita()` para cada palavra do gabarito e falha (saída ≠ 0) se alguma não bater. `tests/run_tests.sh` já propaga essa falha para `make test`.
5. Se o caso cobrir uma operação específica (conversão, minimização, produto…), prefira também um teste dedicado em `tests/test_<modulo>.c` usando o oráculo por força bruta (`tests/equiv.h`, issue #21) — o gabarito escrito à mão cobre a leitura/simulação, o oráculo cobre a propriedade matemática da operação.

## Usar (menu)
`bin/lfa` abre o menu. Ele guarda uma **lista de autômatos**: os carregados (a opção 1 carrega todos os autômatos presentes no arquivo) e os gerados pelas operações. Cada operação pede o índice do autômato na lista, ou de A e B nas operações 6–8. O resultado entra no fim da lista, a tabela é impressa e o menu oferece exportar.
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
- A listagem mostra o tipo de cada autômato e de onde ele veio, por exemplo `[3] AFD completo  5 estados  afn_para_afd([2])`.
- Se uma operação exige AFD (5 a 9) e o autômato não é, o menu sugere converter com a opção 4.
- Ao carregar um arquivo JSON (opção 1), **todos os autômatos contidos no arquivo** são inseridos na lista de uma só vez.
- A opção `P` (ou a subopção `p` dentro de `T) Testar palavras`, que oferece `(t/a/p)` para terminal, arquivo ou palavras-teste) executa automaticamente as palavras-teste (`aceitas` e `rejeitadas`) associadas ao autômato, mostrando esperado vs obtido.
- Em `T` → `t`, digite uma palavra por vez; Enter testa a palavra vazia (ε) e `:sair` encerra o modo. Um símbolo fora do alfabeto gera aviso e a palavra é rejeitada.
- Em `T` → `a`, informe um arquivo com uma palavra por linha. A linha vazia representa ε; o programa mostra cada resultado e o total de aceitas/rejeitadas. O exemplo `exemplos/palavras.txt`, usado com `exemplos/afn_exemplo.txt`, resulta em **3 aceitas e 2 rejeitadas**; o gabarito está em `tests/casos/palavras.esperado`.
- Nos dois modos, palavras acima de 1023 caracteres são truncadas com aviso; o restante da linha é descartado antes da próxima leitura.
- Ao exportar, o formato sai da extensão do arquivo de saída: `.json` (formato principal, reimportável), `.txt` (legado, reimportável), `.dot` (Graphviz) ou `.jff` (JFLAP).
- Entrada inválida só gera um aviso. Ctrl-D encerra.

Exemplo sem digitar nada: `printf '1\nexemplos/quadro_exemplo.json\n4\n0\nn\n0\n' | bin/lfa`.

## Base do produto cartesiano (#16)

`exemplos/op_a.txt` e `exemplos/op_b.txt` são dois AFDs sobre `{a,b}` para exercitar o produto. A base une os alfabetos na ordem de A seguida dos símbolos novos de B, completa transições ausentes com estado morto e percorre apenas pares alcançáveis. Se o alfabeto comum exceder 16 símbolos ou o produto exceder 64 estados alcançáveis, a operação retorna erro.

## Decisões de projeto
- Um único tipo `Automato` para AFD/AFN/AFN-λ; λ é a coluna extra `LAMBDA` de `delta`.
- Sem `malloc`: vetores de tamanho fixo (`MAX_EST = 64`, `MAX_SIM = 16`).
- Conjunto de estados = bitmask de 64 bits (`Conj`).

## Equipe
| Papel | Pessoa | Responsabilidade | Issues | Revisa PRs de |
|---|---|---|---|---|
| P1 (líder) | @JohnPss | núcleo, parser JSON/txt, item 1, item 10, menu, integração | #2–#7, #18, #19, #24, #30 | P2 |
| P2 | @peixotoigor | itens 2 e 3 (fecho-λ, AFN-λ→AFN, AFN→AFD) | #8, #9, #10, #22, #26 | P3 |
| P3 | @joaovitor3105 | itens 4 e 9 (minimização, complemento) + oráculo de equivalência | #11, #12, #13, #21 | P4 |
| P4 | @Lucas-Roseno | itens 5 a 8 (testar palavras, união, interseção, subtração) | #14–#17, #20 | P1 |

Issues compartilhadas por todos: #4 (aprovar formato), #23, #25, #27, #28, #29. O `.github/CODEOWNERS` pede a revisão do anel automaticamente.

## Organização do time
- Relatório técnico: [`docs/relatorio.md`](docs/relatorio.md)
- Plano completo: [`docs/PLANO.md`](docs/PLANO.md)
- Como contribuir (branches, commits, PRs, revisão): [`CONTRIBUTING.md`](CONTRIBUTING.md)
- Quadro Kanban: aba **Projects** do repositório · Issues por milestone M0–M4.
