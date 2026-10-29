# Como contribuir

## Fluxo
1. Pegue uma issue do quadro (coluna **A fazer**) atribuída a você e mova para **Em andamento**.
2. `git checkout main && git pull && git checkout -b feat/<NN>-<descricao>` (ex.: `feat/03-afn-para-afd`).
3. Commits pequenos no padrão `feat: ...`, `fix: ...`, `test: ...`, `docs: ...`, `refactor: ...`.
4. `make && make test` sem warnings antes de abrir o PR.
5. Abra o PR com o template, escreva `Closes #N`. O card vai para **Em revisão**.
6. O revisor designado (anel abaixo) **compila e roda** o código; só então aprova.
7. Merge por **squash**. Apague a branch.

## Revisão em anel
P1 @JohnPss revisa P2 · P2 @peixotoigor revisa P3 · P3 @joaovitor3105 revisa P4 · P4 @Lucas-Roseno revisa P1.
O `.github/CODEOWNERS` já pede essa revisão automaticamente quando o PR mexe nos arquivos de cada módulo.

## Regras de código
- C99, `-Wall -Wextra -pedantic -Werror`, sem `malloc` (salvo decisão do grupo em issue).
- Funções ≤ 30 linhas; nomes em português; um comentário "o que faz e por quê" por função.
- Funções de conversão/operação **não** alteram a entrada (`const Automato *in`) e devolvem `0` ok / `!= 0` erro.
- Não altere assinaturas dos `.h` sem abrir issue e avisar o grupo.

## Definition of Done
Compila sem warnings · testes do item passam · equivalência por força bruta passa · casos extremos tratados · comentado · exemplo em `exemplos/` (.json ou .txt) + linha no README · PR aprovado e mergeado.
