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

# Roda o menu com as linhas dadas como entrada (uma por argumento).
menu() {
    printf '%s\n' "$@" | $T $RUNNER "$LFA" > "$SAIDA" 2>&1 || { echo "  FALHOU tests/test_menu.sh: menu saiu com erro"; falhou=1; }
    if grep -q -e "Sanitizer" -e "runtime error" -e "ERROR SUMMARY: [^0]" -e "uninitialised" "$SAIDA"; then
        echo "  FALHOU tests/test_menu.sh: erro de sanitizer/valgrind"
        falhou=1
    fi
}

# 1) Fluxo: carregar -> item 1 -> item 2 -> item 3 -> exportar .txt -> reabrir o exportado.
rm -f bin/test_menu.txt
menu 1 exemplos/multi_inicial.txt  2 0 n  3 1 n  4 2 s bin/test_menu.txt  L  0
tem "[0] varios iniciais   4 estados  exemplos/multi_inicial.txt"
tem "[1] AFN-lambda        5 estados  multi_ini_para_afnlambda([0])"
tem "[2] AFN               5 estados  afnlambda_para_afn([1])"
tem "[3] AFD completo      5 estados  afn_para_afd([2])"
tem "Salvo em bin/test_menu.txt"
$RUNNER "$LFA" --mostra bin/test_menu.txt > /dev/null 2>&1 || { echo "  FALHOU tests/test_menu.sh: o .txt exportado nao reabre"; falhou=1; }

# 2) Fluxo JSON: carregar JSON -> executar palavras-teste (P) -> exportar .json -> reabrir.
rm -f bin/test_menu.json
menu 1 exemplos/quadro_exemplo.json  P 0  E 0 bin/test_menu.json  0
tem "[0] AFN-lambda        3 estados  automato1"
tem "Palavra \"abab\": esperado ACEITA, obtido ACEITA [OK]"
tem "Palavra \"abb\": esperado REJEITA, obtido REJEITA [OK]"
tem "Resultado: 4/4 testes passaram."
tem "Salvo em bin/test_menu.json"
$RUNNER "$LFA" --mostra bin/test_menu.json > /dev/null 2>&1 || { echo "  FALHOU tests/test_menu.sh: o .json exportado nao reabre"; falhou=1; }

# 3) Entradas invalidas: avisam e o menu continua.
longa=$(awk 'BEGIN { while (i++ < 600) printf "a" }')
menu x 99 "" 5  1 exemplos/afn_exemplo.txt  5 abc  5 -1  5 99999999999999999999  5 0 \
     "$longa"  1 nao_existe.txt  E 0 saida.pdf  " m "  0  0
tem "Opcao invalida."
tem "Lista vazia: carregue um automato com a opcao 1."
tem "Indice invalido."
tem "[0] nao e AFD (AFN). Converta antes com a opcao 4 (AFN -> AFD)."
tem "nao_existe.txt: nao foi possivel abrir o arquivo"
tem "Use um nome terminado em .json, .txt, .dot ou .jff."
tem "[0] AFN - exemplos/afn_exemplo.txt"

# 4) Lista cheia: a 33a carga avisa antes, em vez de perder o automato.
cheia=$(awk 'BEGIN { for (i = 0; i < 33; i++) print "1\nexemplos/afn_exemplo.txt" }')
menu $cheia 0
tem "[31] AFN"
tem "Lista cheia (32 automatos)."

# 5) Fim da entrada (Ctrl-D) no menu ou no meio de uma pergunta encerra, sem laco infinito.
menu
menu 1
menu 1 exemplos/afn_exemplo.txt 4

# 6) Fluxo completo: carregar -> AFN -> AFD -> minimizar -> complemento -> testar -> exportar.
rm -f bin/test_menu_fluxo.json
menu 1 exemplos/afn_exemplo.txt  4 0 n  5 1 n  9 2 n  T 3 t ab "" "" :sair  E 3 bin/test_menu_fluxo.json  0
tem "[1] AFD completo"
tem "afd_minimiza([1])"
tem "afd_complemento([2])"
tem "Salvo em bin/test_menu_fluxo.json"
$RUNNER "$LFA" --mostra bin/test_menu_fluxo.json > /dev/null 2>&1 || { echo "  FALHOU tests/test_menu.sh: o fluxo exportado nao reabre"; falhou=1; }

# 7) Uniao, intersecao e subtracao (issues #16/#17): calculam o produto de verdade.
menu 1 exemplos/op_a.txt  1 exemplos/op_b.txt  6 0 1 n  7 0 1 n  8 0 1 n  L  0
tem "[2] AFD completo      4 estados  afd_uniao([0], [1])"
tem "[3] AFD completo      4 estados  afd_intersecao([0], [1])"
tem "[4] AFD completo      4 estados  afd_subtracao([0], [1])"

if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/test_menu.sh" "FALHOU"; exit 1; fi
printf '%-28s %s\n' "tests/test_menu.sh" "ok"
