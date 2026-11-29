#!/bin/sh
# Teste de fumaca do menu (issue #18): alimenta bin/lfa pelo stdin e confere a saida.
# Chamado por tests/run_tests.sh, a partir da raiz do repo.
falhou=0
BIN="${BIN_DIR:-bin}"   # variante testada (bin ou bin/asan)
LFA="$BIN/lfa"
SAIDA=bin/test_menu_saida.txt
T=""
command -v timeout > /dev/null && T="timeout 10"    # se o menu entrar em laco, o teste falha em vez de travar
[ -n "$RUNNER" ] && command -v timeout > /dev/null && T="timeout 60"

# A saida do ultimo menu contem o trecho?
tem() {
    grep -qF -- "$1" "$SAIDA" || { echo "  FALHOU tests/test_menu.sh: faltou \"$1\""; falhou=1; }
}
nao_tem() {
    ! grep -qF -- "$1" "$SAIDA" || { echo "  FALHOU tests/test_menu.sh: nao devia ter \"$1\""; falhou=1; }
}
# Alguma linha da saida contem todos os trechos dados (colunas da listagem)?
linha() {
    filtro=$(cat "$SAIDA")
    for trecho in "$@"; do filtro=$(printf '%s\n' "$filtro" | grep -F -- "$trecho"); done
    [ -n "$filtro" ] || { echo "  FALHOU tests/test_menu.sh: nenhuma linha com: $*"; falhou=1; }
}

# Roda o menu com as linhas dadas como entrada (uma por argumento).
menu() {
    printf '%s\n' "$@" | $T $RUNNER "$LFA" > "$SAIDA" 2>&1 || { echo "  FALHOU tests/test_menu.sh: menu saiu com erro"; falhou=1; }
    if grep -q -e "Sanitizer" -e "runtime error" -e "ERROR SUMMARY: [^0]" -e "uninitialised" "$SAIDA"; then
        echo "  FALHOU tests/test_menu.sh: erro de sanitizer/valgrind"
        falhou=1
    fi
}

# As exportacoes vao para a pasta de saida; nos testes ela fica em bin/ (LFA_SAIDA), longe de output/.
export LFA_SAIDA=bin/saida_menu
rm -rf "$LFA_SAIDA"

# 1) Fluxo: carregar -> item 1 -> item 2 -> item 3 -> exportar .json -> reabrir o exportado.
#    Com 1 automato so em memoria o menu usa ele direto (sem pedir indice) e diz qual foi.
#    A pasta de saida ainda nao existe: o menu tem que cria-la.
menu 1 exemplos/multi_inicial.json  2 n  3 1 n  4 2 s test_menu.json  L  0
tem "Em memória: nenhum autômato (use 1 para carregar)"
tem "Usando [0] multi_inicial (único em memória)."
linha " 0  multi_inicial" "vários iniciais · 4 estados"
linha " 1  multi_ini_para_afnlambda([0])" "AFN-λ de mul…" "AFN-λ · 5 estados"
linha " 2  afnlambda_para_afn([1])" "AFN · 5 estados"
linha " 3  afn_para_afd([2])" "AFD · 5 estados"
tem "Em memória: 4 autômatos (L para listar)"
tem "Nome do arquivo (.json, .dot ou .jff; vai para bin/saida_menu/): test_menu.json"
tem "Salvo em bin/saida_menu/test_menu.json"
$RUNNER "$LFA" --mostra bin/saida_menu/test_menu.json > /dev/null 2>&1 || { echo "  FALHOU tests/test_menu.sh: o .json exportado nao reabre"; falhou=1; }

# 2) Fluxo JSON: carregar JSON -> executar palavras-teste (P) -> exportar .json/.dot -> reabrir.
menu 1 exemplos/quadro_exemplo.json  P  E quadro.json  E quadro.dot  0
tem "[0] automato1"
tem "    AFN-λ · 3 estados"
tem "Testando [0] automato1"
linha "  abab " "ACEITA      ACEITA      ok"
linha "  abb " "REJEITADA   REJEITADA   ok"
tem "Resultado: 4/4 palavras-teste corretas."
tem "Salvo em bin/saida_menu/quadro.json"
tem "Salvo em bin/saida_menu/quadro.dot"
$RUNNER "$LFA" --mostra bin/saida_menu/quadro.json > /dev/null 2>&1 || { echo "  FALHOU tests/test_menu.sh: o .json exportado nao reabre"; falhou=1; }

# 3) Entradas invalidas: avisam e o menu continua.
longa=$(awk 'BEGIN { while (i++ < 600) printf "a" }')
menu x 99 "" 5  1 exemplos/afn_exemplo.json  5  6  1 0 exemplos/afn_exemplo.json  5 abc  5 -1 \
     5 99999999999999999999  5 0  6 0  "$longa"  1 nao_existe.json  1 exemplos/palavras.txt  1 999 \
     E 0 saida.pdf  E 0 saida.txt  E 0 ../fora.json  " m "  0  0
tem "Opção inválida: digite um dos códigos do menu"
tem "Nenhum autômato em memória: carregue um com a opção 1."
tem "Índice inválido: escolha um número de 0 a 1."
tem "[0] é AFN, não AFD. Converta antes com a opção 4 (AFN -> AFD)."
tem "Esta operação precisa de 2 autômatos (só há 1): carregue outro com a opção 1."
tem "nao_existe.json: não foi possível abrir o arquivo"
tem "exemplos/palavras.txt: formato não suportado"
tem "Número inválido: escolha de 0 a "
tem "Use um nome terminado em .json, .dot ou .jff."
tem "Digite só o nome do arquivo (sem pastas); ele vai para bin/saida_menu/."
tem "[1] afn_exemplo"
[ -e bin/fora.json ] && { echo "  FALHOU tests/test_menu.sh: exportou fora da pasta de saida"; falhou=1; }
[ -e bin/saida_menu/saida.txt ] && { echo "  FALHOU tests/test_menu.sh: exportou .txt"; falhou=1; }

# 3b) Opcao 1: os .json de exemplos/ aparecem numerados em ordem alfabetica e o numero carrega.
num=$(ls exemplos | grep '\.json$' | LC_ALL=C sort | grep -nx 'afd_par_a.json' | cut -d: -f1)
menu 1 "$num"  0
linha "  $num  afd_par_a.json"
tem "   0  outro arquivo (digitar o caminho)"
tem "[0] afd_par_a"
tem "Em memória: 1 autômato (L para listar)"

# 3c) Item 1 com um unico inicial: avisa e nao gera copia.
menu 1 exemplos/afd_par_a.json  2  L  0
tem "[0] já tem um único estado inicial (par); nada a converter."
nao_tem "multi_ini_para_afnlambda"

# 4) Lista cheia: a 33a carga avisa antes, em vez de perder o automato.
cheia=$(awk 'BEGIN { for (i = 0; i < 33; i++) print "1\nexemplos/afn_exemplo.json" }')
menu $cheia 0
tem "[31] afn_exemplo"
tem "Memória cheia (32 autômatos)."

# 5) Fim da entrada (Ctrl-D) no menu ou no meio de uma pergunta encerra, sem laco infinito.
menu
menu 1
menu 1 exemplos/afn_exemplo.json 4

# 6) Fluxo completo: carregar -> AFN -> AFD -> minimizar -> complemento -> testar -> exportar.
rm -f bin/saida_menu/fluxo.json
menu 1 exemplos/afn_exemplo.json  4 n  5 1 n  9 2 n  T 3 t ab "" "" :sair  E 3 fluxo.json  0
tem "[1] afn_para_afd([0]) — AFD de afn_exemplo"
tem "afd_minimiza([1])"
tem "afd_complemento([2])"
tem "Total: 3 palavras · 2 aceitas · 1 rejeitada"
tem "Salvo em bin/saida_menu/fluxo.json"
$RUNNER "$LFA" --mostra bin/saida_menu/fluxo.json > /dev/null 2>&1 || { echo "  FALHOU tests/test_menu.sh: o fluxo exportado nao reabre"; falhou=1; }

# 7) Uniao, intersecao e subtracao (issues #16/#17): calculam o produto de verdade.
#    Os estados-par aparecem como (p,q) e A/B sao pedidos com nomes claros.
menu 1 exemplos/op_a.json  1 exemplos/op_b.json  6 0 1 n  7 0 1 n  8 0 1 n  L  0
tem "Primeiro autômato (A): 0"
tem "Segundo autômato (B): 1"
linha " 2  afd_uniao([0], [1])" "AFD · 4 estados"
linha " 3  afd_intersecao([0], [1])" "AFD · 4 estados"
linha " 4  afd_subtracao([0], [1])" "AFD · 4 estados"
tem "Iniciais: (par,nao_b)"
tem "->  (par,nao_b)"

# 8) Operacao binaria com automato que nao e AFD: avisa logo depois de escolher.
menu 1 exemplos/afn_exemplo.json  1 exemplos/op_a.json  6 0  0
tem "[0] é AFN, não AFD. Converta antes"
nao_tem "Segundo autômato (B)"

# 9) Submenu de T le a opcao como o menu principal: " t" vale, "abc" nao.
menu 1 exemplos/afd_par_a.json  T " t" :sair  0
tem "Testando [0] afd_par_a"
nao_tem "Responda t, a ou p."
menu 1 exemplos/afd_par_a.json  T abc  0
tem "Responda t, a ou p."
nao_tem "Arquivo de palavras"

# 10) Opcao 1: numero negativo ou gigante e numero invalido, nao caminho de arquivo.
menu 1 -1  1 1000001  1 " +3 "  0
n_inv=$(grep -c "Número inválido: escolha de 0 a " "$SAIDA")
[ "$n_inv" -eq 2 ] || { echo "  FALHOU tests/test_menu.sh: -1/1000001 deviam ser numero invalido ($n_inv)"; falhou=1; }
nao_tem "formato não suportado"
tem "Em memória: 1 autômato"

# 11) Limites: com 31 em memoria, um arquivo de 2 automatos avisa do espaco livre (1 vaga);
#     --mostra le ate IO_MAX_AUTOS (64) automatos por arquivo, nao so 32.
quase=$(awk 'BEGIN { for (i = 0; i < 31; i++) print "1\nexemplos/afn_exemplo.json" }')
menu $quase 1 exemplos/com_descricao.json 0
tem "o arquivo tem mais autômatos do que o espaço livre em memória (1 vaga)"
awk -v n=64 'BEGIN { printf "{"; for (i = 0; i < n; i++) printf "%s\"a%d\": {\"alfabeto\": [\"a\"], \"estados\": [\"q\"], \"estados-iniciais\": [\"q\"], \"estados-finais\": [], \"transicoes\": []}", i ? "," : "", i; print "}" }' > bin/saida_menu/64_automatos.json
$T $RUNNER "$LFA" --mostra bin/saida_menu/64_automatos.json > "$SAIDA" 2>&1 ||
    { echo "  FALHOU tests/test_menu.sh: --mostra com 64 automatos"; falhou=1; }
tem "=== a63 ==="

if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/test_menu.sh" "FALHOU"; exit 1; fi
printf '%-28s %s\n' "tests/test_menu.sh" "ok"
