#!/bin/sh
# Roda todos os testes (chamado por "make test", a partir da raiz do repo).
# Para cada tests/test_X.c roda bin/test_X, que retorna 0 se passou.
# (Ir pelos fontes evita rodar binarios velhos que sobraram em bin/ de outra branch.)
falhou=0
# BIN_DIR escolhe a variante a testar (padrao bin; "make test-asan" usa bin/asan).
# RUNNER envolve cada execucao (ex.: valgrind em "make valgrind").
BIN="${BIN_DIR:-bin}"
export BIN_DIR="$BIN"
export RUNNER="${RUNNER:-}"

$RUNNER "$BIN/lfa" --selftest > /dev/null || { echo "selftest FALHOU"; falhou=1; }

for fonte in tests/test_*.c; do
    t="$BIN/$(basename "$fonte" .c)"
    $RUNNER "$t" || falhou=1
done

# Testes que rodam o programa inteiro (ex.: o menu pelo stdin).
for script in tests/test_*.sh tests/fluxo.sh; do
    sh "$script" || falhou=1
done

if [ "$falhou" -ne 0 ]; then
    echo "testes: FALHARAM"
    exit 1
fi
echo "testes: ok"
