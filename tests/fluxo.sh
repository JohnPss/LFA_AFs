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

# Roda o menu com as linhas dadas como entrada (uma por argumento). Com um unico automato
# em memoria o menu usa ele direto, sem pedir o indice.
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

# As exportacoes do menu vao para a pasta de saida (output/ por padrao); aqui, bin/fluxo.
export LFA_SAIDA=bin/fluxo
rm -rf "$LFA_SAIDA"

# 1) AFN-lambda com ciclo de lambda -> AFN -> AFD -> minimizar -> exportar
#    .json -> reabre e e equivalente ao original (fecho-lambda nao entra em loop).
rm -f bin/fluxo/fluxo1.json
menu 1 exemplos/afnlambda_ciclo.json  3 n  4 1 n  5 2 n  E 3 fluxo1.json  0
grep -qF "Salvo em bin/fluxo/fluxo1.json" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (1): nao exportou"; falhou=1; }
equiv_ok "1 afn-lambda ciclo -> afd minimo" exemplos/afnlambda_ciclo.json bin/fluxo/fluxo1.json

# 2) Varios estados iniciais -> AFN-lambda -> AFN -> AFD -> minimizar ->
#    exportar -> reabre e e equivalente ao original.
rm -f bin/fluxo/fluxo2.json
menu 1 exemplos/multi_inicial.json  2 n  3 1 n  4 2 n  5 3 n  E 4 fluxo2.json  0
grep -qF "Salvo em bin/fluxo/fluxo2.json" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (2): nao exportou"; falhou=1; }
equiv_ok "2 varios iniciais -> afd minimo" exemplos/multi_inicial.json bin/fluxo/fluxo2.json

# 3) Dois AFDs -> uniao, intersecao e subtracao -> minimizar cada resultado ->
#    exportar os dois lados -> o minimizado e equivalente ao nao minimizado
#    (a minimizacao nao pode mudar a linguagem, so reduzir estados).
rm -f bin/fluxo/fluxo3_uniao.json bin/fluxo/fluxo3_uniao_min.json bin/fluxo/fluxo3_inter.json \
      bin/fluxo/fluxo3_inter_min.json bin/fluxo/fluxo3_sub.json bin/fluxo/fluxo3_sub_min.json
menu 1 exemplos/op_a.json  1 exemplos/op_b.json \
     6 0 1 n  7 0 1 n  8 0 1 n \
     5 2 n  5 3 n  5 4 n \
     E 2 fluxo3_uniao.json      E 5 fluxo3_uniao_min.json \
     E 3 fluxo3_inter.json      E 6 fluxo3_inter_min.json \
     E 4 fluxo3_sub.json        E 7 fluxo3_sub_min.json \
     0
grep -qF "Salvo em bin/fluxo/fluxo3_sub_min.json" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (3): nao exportou tudo"; falhou=1; }
equiv_ok "3 uniao minimizada"      bin/fluxo/fluxo3_uniao.json bin/fluxo/fluxo3_uniao_min.json
equiv_ok "3 intersecao minimizada" bin/fluxo/fluxo3_inter.json bin/fluxo/fluxo3_inter_min.json
equiv_ok "3 subtracao minimizada"  bin/fluxo/fluxo3_sub.json   bin/fluxo/fluxo3_sub_min.json

# 4) AFD -> complemento -> complemento do complemento == original.
rm -f bin/fluxo/fluxo4_orig.json bin/fluxo/fluxo4_dupcomp.json
menu 1 exemplos/op_a.json  9 n  9 1 n  E 0 fluxo4_orig.json  E 2 fluxo4_dupcomp.json  0
grep -qF "Salvo em bin/fluxo/fluxo4_dupcomp.json" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (4): nao exportou"; falhou=1; }
equiv_ok "4 complemento do complemento" bin/fluxo/fluxo4_orig.json bin/fluxo/fluxo4_dupcomp.json

# 5) Exporta em .dot e .jff: confere a estrutura minima de cada formato
#    (o professor abre o .dot no Graphviz e o .jff no JFLAP).
rm -f bin/fluxo/fluxo5.dot bin/fluxo/fluxo5.jff
menu 1 exemplos/op_a.json  E fluxo5.dot  E fluxo5.jff  0
grep -qF "digraph AF {" bin/fluxo/fluxo5.dot || { echo "  FALHOU tests/fluxo.sh (5): .dot sem 'digraph AF'"; falhou=1; }
grep -qF "\"par\" -> \"impar\"" bin/fluxo/fluxo5.dot || { echo "  FALHOU tests/fluxo.sh (5): .dot sem a transicao esperada"; falhou=1; }
grep -qF "<type>fa</type>" bin/fluxo/fluxo5.jff || { echo "  FALHOU tests/fluxo.sh (5): .jff sem '<type>fa</type>'"; falhou=1; }
if command -v xmllint > /dev/null; then
    xmllint --noout bin/fluxo/fluxo5.jff || { echo "  FALHOU tests/fluxo.sh (5): .jff nao e XML valido"; falhou=1; }
fi

# 6) A partir de um JSON com "palavras-teste" embutidas (formato oficial do
#    professor): AFN-lambda -> AFN -> AFD -> minimizar -> exporta .json ->
#    bin/equiv confere a equivalencia por forca bruta E que as palavras-teste
#    do arquivo original ainda valem no resultado final da pipeline.
rm -f bin/fluxo/fluxo6.json
menu 1 exemplos/quadro_exemplo.json  3 n  4 1 n  5 2 n  E 3 fluxo6.json  0
grep -qF "Salvo em bin/fluxo/fluxo6.json" "$SAIDA" || { echo "  FALHOU tests/fluxo.sh (6): nao exportou"; falhou=1; }
equiv_ok "6 json oficial com palavras-teste" exemplos/quadro_exemplo.json bin/fluxo/fluxo6.json

rm -rf "$LFA_SAIDA" "$SAIDA"
if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/fluxo.sh" "FALHOU"; exit 1; fi
printf '%-28s %s\n' "tests/fluxo.sh" "ok"
