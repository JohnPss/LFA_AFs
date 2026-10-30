#!/bin/sh
# Teste do executavel bin/equiv (issue #21): .txt, .json, sintaxe :nome, mesmo arquivo e erros.
falhou=0
BIN="${BIN_DIR:-bin}"
EQUIV="$BIN/equiv"
SAIDA=bin/test_equiv_cli.txt

checa_san() {
    if grep -q -e "Sanitizer" -e "runtime error" -e "ERROR SUMMARY: [^0]" -e "uninitialised" "$SAIDA"; then
        echo "  FALHOU tests/test_equiv.sh: erro de sanitizer/valgrind"
        falhou=1
    fi
}

# 1) Equivalentes: .json:nome vs .txt legado (mesma linguagem (a|b)*ab) + palavras-teste do JSON.
$RUNNER "$EQUIV" exemplos/varios_automatos.json:afn_exemplo exemplos/afn_exemplo.txt > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 0 ] || ! grep -qF "EQUIVALENTES (tamanho 0..8)" "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: varios_automatos.json:afn_exemplo vs afn_exemplo.txt (rc=$rc)"
    falhou=1
fi

# 2) Equivalentes: dois arquivos .json com N explicito (N = 6).
$RUNNER "$EQUIV" exemplos/quadro_exemplo.json tests/casos/validos/quadro_exemplo.json 6 > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 0 ] || ! grep -qF "EQUIVALENTES (tamanho 0..6)" "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: quadro_exemplo.json N=6 (rc=$rc)"
    falhou=1
fi

# 3) Diferentes no mesmo arquivo .json: bin/equiv arquivo.json automato1 automato2 [N]
$RUNNER "$EQUIV" exemplos/varios_automatos.json afn_exemplo afd_par_a > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 1 ] || ! grep -qF 'DIFERENTES: contraexemplo "" (A=REJEITA, B=ACEITA)' "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: dois automatos diferentes no mesmo JSON (rc=$rc)"
    falhou=1
fi

# 4) Diferentes com sintaxe arquivo.json:nome e N explicito (N = 5).
$RUNNER "$EQUIV" exemplos/varios_automatos.json:afn_exemplo exemplos/conjuntos_chaves.json:afn_chaves 5 > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 1 ] || ! grep -qF 'DIFERENTES: contraexemplo "a"' "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: contraexemplo entre afn_exemplo e afn_chaves (rc=$rc)"
    falhou=1
fi

# 5) Erros: limite > 5 milhoes (|Sigma|=2, N=25 -> 2^25 > 5M), automato inexistente e argumentos invalidos.
for args in \
    "exemplos/afn_exemplo.txt exemplos/afn_exemplo.txt 25" \
    "exemplos/varios_automatos.json afn_exemplo nao_existe" \
    "exemplos/varios_automatos.json:invalido exemplos/afn_exemplo.txt" \
    "exemplos/afn_exemplo.txt"; do
    # shellcheck disable=SC2086
    $RUNNER "$EQUIV" $args > "$SAIDA" 2>&1
    rc=$?
    checa_san
    if [ "$rc" -lt 2 ]; then
        echo "  FALHOU tests/test_equiv.sh: deveria falhar para args '$args' (rc=$rc)"
        falhou=1
    fi
done

rm -f "$SAIDA" bin/test_equiv_tmp.json
if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/test_equiv.sh" "FALHOU"; exit 1; fi
printf '%-28s %s\n' "tests/test_equiv.sh" "ok"
