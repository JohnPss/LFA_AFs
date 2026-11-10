#!/bin/sh
# Fluxo completo ponta-a-ponta (issue #26): a saida de cada modulo e entrada
# valida do proximo, atraves do programa real (menu por stdin), nao so das
# funcoes em C isoladas. Cada cenario fecha com bin/equiv (oraculo de forca
# bruta, issue #21) comparando o arquivo original com o resultado exportado
# e reimportado - isso cobre nomes gerados ({q0,q1}, pares do produto, etc.)
# sobreviverem ao export/reimport.
falhou=0
BIN="${BIN_DIR:-bin}"
LFA="$BIN/lfa"
EQUIV="$BIN/equiv"
SAIDA=bin/test_fluxo_saida.txt
T=""
command -v timeout > /dev/null && T="timeout 10"
[ -n "$RUNNER" ] && command -v timeout > /dev/null && T="timeout 60"

# Roda o menu com as linhas dadas como entrada (uma por argumento).
menu() {
    printf '%s\n' "$@" | $T $RUNNER "$LFA" > "$SAIDA" 2>&1
    if grep -q -e "Sanitizer" -e "runtime error" -e "ERROR SUMMARY: [^0]" -e "uninitialised" "$SAIDA"; then
        echo "  FALHOU tests/fluxo.sh: erro de sanitizer/valgrind"
        falhou=1
    fi
}

# bin/equiv arq1 arq2: falha o teste se nao disser EQUIVALENTES.
equiv_ok() {
    rotulo="$1"; shift
    out=$($RUNNER "$EQUIV" "$@" 2>&1)
    rc=$?
    if echo "$out" | grep -q -e "Sanitizer" -e "runtime error" -e "uninitialised"; then
        echo "  FALHOU tests/fluxo.sh ($rotulo): erro de sanitizer"
        falhou=1
    fi
    if [ "$rc" -ne 0 ] || ! echo "$out" | grep -qF "EQUIVALENTES"; then
        echo "  FALHOU tests/fluxo.sh ($rotulo): esperava EQUIVALENTES, saida: $out (rc=$rc)"
        falhou=1
    fi
}

mkdir -p bin

# 1) AFN-lambda com ciclo de lambda -> AFN -> AFD -> minimizar -> exportar
#    .txt -> reabre e e equivalente ao original (fecho-lambda nao entra em loop).
rm -f bin/fluxo1.txt
menu 1 exemplos/afnlambda_ciclo.txt  3 0 n  4 1 n  5 2 n  E 3 bin/fluxo1.txt  0
grep -qF "Salvo em bin/fluxo1.txt" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (1): nao exportou"; falhou=1; }
equiv_ok "1 afn-lambda ciclo -> afd minimo" exemplos/afnlambda_ciclo.txt bin/fluxo1.txt

# 2) Varios estados iniciais -> AFN-lambda -> AFN -> AFD -> minimizar ->
#    exportar -> reabre e e equivalente ao original.
rm -f bin/fluxo2.txt
menu 1 exemplos/multi_inicial.txt  2 0 n  3 1 n  4 2 n  5 3 n  E 4 bin/fluxo2.txt  0
grep -qF "Salvo em bin/fluxo2.txt" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (2): nao exportou"; falhou=1; }
equiv_ok "2 varios iniciais -> afd minimo" exemplos/multi_inicial.txt bin/fluxo2.txt

# 3) Dois AFDs -> uniao, intersecao e subtracao -> minimizar cada resultado ->
#    exportar os dois lados -> o minimizado e equivalente ao nao minimizado
#    (a minimizacao nao pode mudar a linguagem, so reduzir estados).
rm -f bin/fluxo3_uniao.txt bin/fluxo3_uniao_min.txt bin/fluxo3_inter.txt \
      bin/fluxo3_inter_min.txt bin/fluxo3_sub.txt bin/fluxo3_sub_min.txt
menu 1 exemplos/op_a.txt  1 exemplos/op_b.txt \
     6 0 1 n  7 0 1 n  8 0 1 n \
     5 2 n  5 3 n  5 4 n \
     E 2 bin/fluxo3_uniao.txt      E 5 bin/fluxo3_uniao_min.txt \
     E 3 bin/fluxo3_inter.txt      E 6 bin/fluxo3_inter_min.txt \
     E 4 bin/fluxo3_sub.txt        E 7 bin/fluxo3_sub_min.txt \
     0
grep -qF "Salvo em bin/fluxo3_sub_min.txt" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (3): nao exportou tudo"; falhou=1; }
equiv_ok "3 uniao minimizada"      bin/fluxo3_uniao.txt bin/fluxo3_uniao_min.txt
equiv_ok "3 intersecao minimizada" bin/fluxo3_inter.txt bin/fluxo3_inter_min.txt
equiv_ok "3 subtracao minimizada"  bin/fluxo3_sub.txt   bin/fluxo3_sub_min.txt

# 4) AFD -> complemento -> complemento do complemento == original.
rm -f bin/fluxo4_orig.txt bin/fluxo4_dupcomp.txt
menu 1 exemplos/op_a.txt  9 0 n  9 1 n  E 0 bin/fluxo4_orig.txt  E 2 bin/fluxo4_dupcomp.txt  0
grep -qF "Salvo em bin/fluxo4_dupcomp.txt" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (4): nao exportou"; falhou=1; }
equiv_ok "4 complemento do complemento" bin/fluxo4_orig.txt bin/fluxo4_dupcomp.txt

# 5) Exporta em .dot e .jff: confere a estrutura minima de cada formato
#    (o professor abre o .dot no Graphviz e o .jff no JFLAP).
rm -f bin/fluxo5.dot bin/fluxo5.jff
menu 1 exemplos/op_a.txt  E 0 bin/fluxo5.dot  E 0 bin/fluxo5.jff  0
grep -qF "digraph AF {" bin/fluxo5.dot || { echo "  FALHOU tests/fluxo.sh (5): .dot sem 'digraph AF'"; falhou=1; }
grep -qF "\"par\" -> \"impar\"" bin/fluxo5.dot || { echo "  FALHOU tests/fluxo.sh (5): .dot sem a transicao esperada"; falhou=1; }
grep -qF "<type>fa</type>" bin/fluxo5.jff || { echo "  FALHOU tests/fluxo.sh (5): .jff sem '<type>fa</type>'"; falhou=1; }
if command -v xmllint > /dev/null; then
    xmllint --noout bin/fluxo5.jff || { echo "  FALHOU tests/fluxo.sh (5): .jff nao e XML valido"; falhou=1; }
fi

# 6) A partir de um JSON com "palavras-teste" embutidas (formato oficial do
#    professor): AFN-lambda -> AFN -> AFD -> minimizar -> exporta .json ->
#    bin/equiv confere a equivalencia por forca bruta E que as palavras-teste
#    do arquivo original ainda valem no resultado final da pipeline.
rm -f bin/fluxo6.json
menu 1 exemplos/quadro_exemplo.json  3 0 n  4 1 n  5 2 n  E 3 bin/fluxo6.json  0
grep -qF "Salvo em bin/fluxo6.json" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (6): nao exportou"; falhou=1; }
equiv_ok "6 json oficial com palavras-teste" exemplos/quadro_exemplo.json bin/fluxo6.json

rm -f bin/fluxo1.txt bin/fluxo2.txt bin/fluxo3_*.txt bin/fluxo4_*.txt bin/fluxo5.dot bin/fluxo5.jff bin/fluxo6.json "$SAIDA"
if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/fluxo.sh" "FALHOU"; exit 1; fi
printf '%-28s %s\n' "tests/fluxo.sh" "ok"
