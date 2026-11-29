#!/bin/sh
# Teste do executavel bin/equiv (issue #21): .json, sintaxe :nome, mesmo arquivo e erros.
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

# 1) Equivalentes: .json:nome vs outro .json (mesma linguagem (a|b)*ab) + palavras-teste dos dois.
$RUNNER "$EQUIV" exemplos/varios_automatos.json:afn_exemplo exemplos/afn_exemplo.json > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 0 ] || ! grep -qF "EQUIVALENTES (tamanho 0..8)" "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: varios_automatos.json:afn_exemplo vs afn_exemplo.json (rc=$rc)"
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

# 5) Erros: limite > 5 milhoes (|Sigma|=2, N=25 -> 2^25 > 5M), automato inexistente, .txt e argumentos invalidos.
for args in \
    "exemplos/afn_exemplo.json exemplos/afn_exemplo.json 25" \
    "exemplos/varios_automatos.json afn_exemplo nao_existe" \
    "exemplos/varios_automatos.json:invalido exemplos/afn_exemplo.json" \
    "exemplos/palavras.txt exemplos/afn_exemplo.json" \
    "exemplos/afn_exemplo.json"; do
    # shellcheck disable=SC2086
    $RUNNER "$EQUIV" $args > "$SAIDA" 2>&1
    rc=$?
    checa_san
    if [ "$rc" -lt 2 ]; then
        echo "  FALHOU tests/test_equiv.sh: deveria falhar para args '$args' (rc=$rc)"
        falhou=1
    fi
done

# 6) CLI argc==4: 'bin/equiv arq.json auto1 2' prioriza dois automatos do mesmo JSON sobre N=2.
cat <<'EOF' > bin/test_equiv_mesmo_json.json
{
  "auto1": {
    "alfabeto": ["a"],
    "estados": ["q0"],
    "estados-iniciais": ["q0"],
    "estados-finais": ["q0"],
    "transicoes": [["q0", "q0", "a"]]
  },
  "2": {
    "alfabeto": ["a"],
    "estados": ["p0"],
    "estados-iniciais": ["p0"],
    "estados-finais": ["p0"],
    "transicoes": [["p0", "p0", "a"]]
  }
}
EOF

$RUNNER "$EQUIV" bin/test_equiv_mesmo_json.json auto1 2 > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 0 ] || ! grep -qF "EQUIVALENTES (tamanho 0..8)" "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: mesmo json com automato '2' (rc=$rc)"
    falhou=1
fi

$RUNNER "$EQUIV" bin/test_equiv_mesmo_json.json auto1 2 3 > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 0 ] || ! grep -qF "EQUIVALENTES (tamanho 0..3)" "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: mesmo json com automato '2' e N=3 (rc=$rc)"
    falhou=1
fi

# 7) Palavra-teste inconsistente no JSON: sai com codigo 3 e mensagem explicita.
cat <<'EOF' > bin/test_equiv_inconsistente.json
{
  "auto": {
    "alfabeto": ["a", "b"],
    "estados": ["q0"],
    "estados-iniciais": ["q0"],
    "estados-finais": [],
    "transicoes": [],
    "palavras-teste": {
      "aceitas": ["a"],
      "rejeitadas": []
    }
  }
}
EOF

$RUNNER "$EQUIV" bin/test_equiv_inconsistente.json bin/test_equiv_inconsistente.json > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 3 ] || ! grep -qF 'PALAVRA-TESTE INCONSISTENTE: "a" (A=REJEITA, B=REJEITA, esperado no JSON=ACEITA)' "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: palavra-teste inconsistente aceitas (rc=$rc)"
    falhou=1
fi

cat <<'EOF' > bin/test_equiv_inconsistente2.json
{
  "auto": {
    "alfabeto": ["a", "b"],
    "estados": ["q0"],
    "estados-iniciais": ["q0"],
    "estados-finais": ["q0"],
    "transicoes": [["q0", "q0", "a"]],
    "palavras-teste": {
      "aceitas": [],
      "rejeitadas": ["a"]
    }
  }
}
EOF

$RUNNER "$EQUIV" bin/test_equiv_inconsistente2.json bin/test_equiv_inconsistente2.json > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 3 ] || ! grep -qF 'PALAVRA-TESTE INCONSISTENTE: "a" (A=ACEITA, B=ACEITA, esperado no JSON=REJEITA)' "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: palavra-teste inconsistente rejeitadas (rc=$rc)"
    falhou=1
fi

# 8) Mensagem consistente de excede_limite sem potencia parcial.
$RUNNER "$EQUIV" exemplos/afn_exemplo.json exemplos/afn_exemplo.json 25 > "$SAIDA" 2>&1
rc=$?
checa_san
if [ "$rc" -ne 2 ] || ! grep -qF "equiv: abortado (|Sigma|^N > 5000000, |Sigma|=2, N=25)" "$SAIDA"; then
    echo "  FALHOU tests/test_equiv.sh: mensagem de excede_limite (rc=$rc)"
    falhou=1
fi

rm -f "$SAIDA" bin/test_equiv_tmp.json bin/test_equiv_mesmo_json.json bin/test_equiv_inconsistente.json bin/test_equiv_inconsistente2.json
if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/test_equiv.sh" "FALHOU"; exit 1; fi
printf '%-28s %s\n' "tests/test_equiv.sh" "ok"
