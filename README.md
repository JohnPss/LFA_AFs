# LFA_AFs

Manipulador de autômatos finitos (AFD, AFN e AFN-λ) em C99 puro, sem bibliotecas externas — trabalho de Linguagens Formais e Autômatos (CEFET-MG).

**Equipe:** @JohnPss, @peixotoigor, @joaovitor3105 e @Lucas-Roseno.

## Requisitos

Qualquer `gcc` com suporte a C99 e `make` (Linux, WSL ou macOS).

## Como compilar e rodar

```sh
git clone https://github.com/JohnPss/LFA_AFs.git
cd LFA_AFs
make
./bin/lfa
```

**Sessão rápida no menu** (a opção `1` lista `exemplos/` numerados):
1. `1` → `5` — carrega `exemplos/afn_exemplo.json` em `[0]`.
2. `4` → `n` — converte o AFN para AFD em `[1]` (sem exportar).
3. `T` → `1` → `t` — digite `ab` (`ACEITA`), `b` (`REJEITADA`) e `:sair` para voltar.
4. `0` — encerra.

Testes e inspeção pela linha de comando:
```sh
make test                                          # roda a suíte de testes
./bin/lfa --mostra exemplos/quadro_professor.json  # imprime as tabelas de um .json
```

## Menu

O menu mantém os autômatos carregados e gerados em memória; cada operação pede o índice na lista (com apenas um autômato, usa `[0]` direto). Mapeamento para o [enunciado](docs/enunciado-quadro.png):

| Opção | O que faz | Enunciado |
|---|---|---|
| `1` | Carregar autômatos de um `.json` (lista `exemplos/` ou caminho) | — |
| `2` | Converter AFN de vários estados iniciais → AFN-λ | Item 1 |
| `3` | Converter AFN-λ → AFN | Item 2 |
| `4` | Converter AFN → AFD | Item 3 |
| `5` | Minimizar AFD | Item 4 |
| `6` | União de dois AFDs (`A ∪ B`) | Item 6 |
| `7` | Interseção de dois AFDs (`A ∩ B`) | Item 7 |
| `8` | Subtração de dois AFDs (`A - B`) | Item 8 |
| `9` | Complemento de um AFD | Item 9 |
| `T` | Testar palavras (`t` terminal, `a` arquivo `.txt`, `p` `palavras-teste`) | Item 5 |
| `E` | Exportar autômato (`.json`, `.dot`, `.jff`) para `output/` | Item 10 |
| `M` / `P` / `L` / `0` | Mostrar tabela (`M`), rodar `palavras-teste` (`P`), listar (`L`), sair (`0`) | — |

## Formato do JSON

Autômatos são lidos **apenas de `.json`**, seguindo o modelo do professor ([`docs/input-format.jpeg`](docs/input-format.jpeg)):

```json
{
  "automato1": {
    "descricao": "Palavras que terminam em a ou ab",
    "alfabeto": {"a", "b"},
    "estados": {"Q0", "Q1", "Q2"},
    "estados-finais": {"Q2"},
    "estados-iniciais": {"Q0"},
    "transicoes": {
      ["Q0", "Q0", "a"], ["Q0", "Q0", "b"],
      ["Q0", "Q1", "a"], ["Q1", "Q2", "b"], ["Q1", "Q2", "&"]
    }
  },
  "palavras-teste": { "aceitas": ["abab", "ab"], "rejeitadas": ["abb", "bbb"] }
}
```

- **Transições e conjuntos:** formato `[origem, destino, simbolo]`, com `"&"`, `"λ"` ou `"ε"` para λ; conjuntos aceitam `{ }` ou `[ ]`, chaves em qualquer ordem e vários autômatos por arquivo (veja `exemplos/`).
- **Campos opcionais e variações:** `"descricao"` (nome legível, opcional; aparece na lista e na tabela), `"estado-inicial"` singular (no lugar de `"estados-iniciais"`, não ambos) e `"palavras-teste"` dentro do autômato ou na raiz logo após ele.
- **Limites:** 256 estados (nome até 31 caracteres), 32 símbolos (1 caractere ASCII visível, sem espaço, `#` ou `&`), 16384 transições, 64 autômatos por arquivo (`--mostra`), 32 autômatos em memória no menu e 64 palavras por lista de `palavras-teste` (até 127 caracteres).

## Testar palavras por arquivo `.txt`

- Na opção `T` → `a`, informe um `.txt` (ex.: `exemplos/palavras.txt`) com **uma palavra por linha**.
- Linha vazia — ou só `&`, `ε` ou `λ` — testa a palavra vazia (palavras > 1023 caracteres são cortadas com aviso).
- Arquivos `.txt` servem apenas para listas de palavras; autômatos entram somente por `.json`.

## Exportação

Use a opção `E` (ou responda `s` após uma operação) e digite só o nome do arquivo, sem pastas.
O arquivo é salvo em `output/` (criada automaticamente) conforme a extensão: `.json` (reimportável), `.dot` (Graphviz) ou `.jff` (JFLAP).

## Mais detalhes

- [Relatório técnico](docs/relatorio.md) — arquitetura, decisões de projeto, algoritmos, limites e testes.
- [Enunciado](docs/enunciado-quadro.png) · [Formato do quadro](docs/input-format.jpeg) · [Plano do projeto](docs/PLANO.md) · [Como contribuir](CONTRIBUTING.md).
