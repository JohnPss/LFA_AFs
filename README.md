# LFA_AFs — Manipulador de Autômatos Finitos em C puro

Trabalho de Linguagens Formais e Autômatos (CEFET). Equipe de 4 pessoas, C99 puro, sem bibliotecas externas.

## Funcionalidades (requisitos do enunciado — ver `docs/enunciado-quadro.png`)

| # | Funcionalidade | Módulo | Status |
|---|---|---|---|
| 1 | AFN de múltiplos estados iniciais → AFN-λ | `src/conv.c` | ✅ |
| 2 | AFN-λ → AFN | `src/conv.c` | ✅ |
| 3 | AFN → AFD | `src/conv.c` | ✅ |
| 4 | Minimizar AFD | `src/minimiza.c` | ⬜ |
| 5 | Testar palavras (terminal e arquivo .txt) | `src/simula.c` | ✅ |
| 6 | União de autômatos (AFD-2) | `src/produto.c` | ⬜ |
| 7 | Interseção (AFD-2) | `src/produto.c` | ⬜ |
| 8 | Subtração (AFD-2) | `src/produto.c` | ⬜ |
| 9 | Complemento (AFD-1) | `src/minimiza.c` | ✅ |
| 10 | Exportar AFs (.txt, .dot, .jff) | `src/exporta.c` | ✅ |

## Compilar e testar
```
make          # gera bin/lfa  (-std=c99 -Wall -Wextra -pedantic -Werror)
make test     # roda tests/run_tests.sh
make asan     # build com AddressSanitizer/UBSan
make valgrind # verifica vazamentos
```

## Formato de arquivo `.txt`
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
Regras (qualquer violação mostra `arquivo:linha: mensagem` e o arquivo é recusado):
- As 5 linhas de cabeçalho são obrigatórias e nesta ordem: `alfabeto`, `estados`, `iniciais`, `finais`, `transicoes`.
- Símbolos têm 1 caractere; `&` (lambda) e `#` (comentário) não podem ser símbolos; máximo 16.
- Estados têm nomes distintos, sem espaço, com até 31 caracteres; máximo 64.
- Pelo menos 1 estado inicial; `finais:` pode ficar vazio (linguagem vazia).
- Transição repetida é aceita (não muda nada); finais de linha do Windows (CRLF) são aceitos.

Para conferir um arquivo: `bin/lfa --mostra exemplos/afn_exemplo.txt`.

## Usar (menu)
`bin/lfa` abre o menu. Ele guarda uma **lista de autômatos**: os carregados (opção 1) e os gerados pelas operações. Cada operação pede o índice do autômato na lista, ou de A e B nas operações 6–8. O resultado entra no fim da lista, a tabela é impressa e o menu oferece exportar.
```
 1) Carregar automato (.txt)        6) Uniao          (AFD-2)
 2) Varios iniciais -> AFN-lambda   7) Intersecao     (AFD-2)
 3) AFN-lambda -> AFN               8) Subtracao A-B  (AFD-2)
 4) AFN -> AFD                      9) Complemento    (AFD-1)
 5) Minimizar AFD                   T) Testar palavras
 E) Exportar (.txt, .dot, .jff)     M) Mostrar automato
 L) Listar automatos                0) Sair
```
- A listagem mostra o tipo de cada autômato e de onde ele veio, por exemplo `[3] AFD completo  5 estados  afn_para_afd([2])`.
- Se uma operação exige AFD (5 a 9) e o autômato não é, o menu sugere converter com a opção 4.
- Ao exportar, o formato sai do final do nome: `.txt` (reabre no programa), `.dot` (Graphviz) ou `.jff` (JFLAP).
- Entrada inválida só gera um aviso. Ctrl-D encerra.

Exemplo sem digitar nada: `printf '1\nexemplos/afn_exemplo.txt\n4\n0\nn\n0\n' | bin/lfa`.

## Decisões de projeto
- Um único tipo `Automato` para AFD/AFN/AFN-λ; λ é a coluna extra `LAMBDA` de `delta`.
- Sem `malloc`: vetores de tamanho fixo (`MAX_EST = 64`, `MAX_SIM = 16`).
- Conjunto de estados = bitmask de 64 bits (`Conj`).

## Equipe
| Papel | Pessoa | Responsabilidade | Issues | Revisa PRs de |
|---|---|---|---|---|
| P1 (líder) | @JohnPss | núcleo, parser, item 1, item 10, menu, integração | #2–#7, #18, #19, #24, #30 | P2 |
| P2 | @peixotoigor | itens 2 e 3 (fecho-λ, AFN-λ→AFN, AFN→AFD) | #8, #9, #10, #22, #26 | P3 |
| P3 | @joaovitor3105 | itens 4 e 9 (minimização, complemento) + oráculo de equivalência | #11, #12, #13, #21 | P4 |
| P4 | @Lucas-Roseno | itens 5 a 8 (testar palavras, união, interseção, subtração) | #14–#17, #20 | P1 |

Issues compartilhadas por todos: #4 (aprovar formato), #23, #25, #27, #28, #29. O `.github/CODEOWNERS` pede a revisão do anel automaticamente.

## Organização do time
- Plano completo: [`docs/PLANO.md`](docs/PLANO.md)
- Como contribuir (branches, commits, PRs, revisão): [`CONTRIBUTING.md`](CONTRIBUTING.md)
- Quadro Kanban: aba **Projects** do repositório · Issues por milestone M0–M4.
