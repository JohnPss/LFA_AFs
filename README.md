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
- Para união, interseção e subtração, o alfabeto do resultado contém os símbolos de A seguidos dos símbolos novos de B. Entradas incompletas recebem um estado morto antes da operação. O resultado contém apenas os pares alcançáveis; se o alfabeto ultrapassar 16 símbolos ou o produto ultrapassar 64 estados alcançáveis, a operação informa o erro. A subtração é ordenada: `A−B`.
- Ao carregar um arquivo JSON (opção 1), **todos os autômatos contidos no arquivo** são inseridos na lista de uma só vez.
- A opção `P` (ou a subopção `p` dentro de `T) Testar palavras`, que oferece `(t/a/p)` para terminal, arquivo ou palavras-teste) executa automaticamente as palavras-teste (`aceitas` e `rejeitadas`) associadas ao autômato, mostrando esperado vs obtido.
- Ao exportar, o formato sai da extensão do arquivo de saída: `.json` (formato principal, reimportável), `.txt` (legado, reimportável), `.dot` (Graphviz) ou `.jff` (JFLAP).
- Entrada inválida só gera um aviso. Ctrl-D encerra.

Exemplo sem digitar nada: `printf '1\nexemplos/quadro_exemplo.json\n4\n0\nn\n0\n' | bin/lfa`.

### Exemplos das operações binárias

`exemplos/op_a.txt` aceita palavras com quantidade par de `a`; `exemplos/op_b.txt` aceita palavras terminadas em `b`; `exemplos/op_c.txt` aceita palavras sobre `{b,c}` que contenham `c`. Os caminhos abaixo são relativos à raiz do repositório: digite o prefixo `exemplos/` ao carregar cada arquivo.

1. Inicie `bin/lfa`, escolha `1` e digite `exemplos/op_a.txt`; escolha `1` novamente e digite `exemplos/op_b.txt`. A e B terão índices 0 e 1. Nas opções 6, 7 e 8, informe A=0, B=1 e responda `n` à pergunta de exportação. Os resultados serão [2], [3] e [4], todos AFDs completos de quatro estados. União tem três finais (`par,nao_b`, `par,fim_b`, `impar,fim_b`); interseção tem apenas `par,fim_b`; subtração A−B tem apenas `par,nao_b`.
2. Reinicie `bin/lfa`, carregue **exatamente** `exemplos/op_a.txt` e `exemplos/op_c.txt` (índices 0 e 1), escolha `6` e informe A=0, B=1. O resultado [2] deve ter alfabeto `{a, b, c}`, cinco estados alcançáveis e três finais (`par,sem_c`, `morto,com_c`, `par,morto`). O estado `morto` representa uma palavra que usou um símbolo ausente do alfabeto original daquele AFD. Essa união aceita `ε`, `b` e `c`, mas rejeita `a` e `ac`. As propriedades de aceitação são conferidas automaticamente por `bin/test_produto`; o modo interativo de testar palavras ainda depende da issue #15.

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
- Plano completo: [`docs/PLANO.md`](docs/PLANO.md)
- Como contribuir (branches, commits, PRs, revisão): [`CONTRIBUTING.md`](CONTRIBUTING.md)
- Quadro Kanban: aba **Projects** do repositório · Issues por milestone M0–M4.
