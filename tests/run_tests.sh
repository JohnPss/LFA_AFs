#!/bin/sh
# Roda todos os testes (chamado por "make test", a partir da raiz do repo).
# Cada bin/test_* retorna 0 se passou; o script falha se qualquer um falhar.
falhou=0

./bin/lfa --selftest > /dev/null || { echo "selftest FALHOU"; falhou=1; }

for t in bin/test_*; do
    [ -x "$t" ] || continue
    "$t" || falhou=1
done

if [ "$falhou" -ne 0 ]; then
    echo "testes: FALHARAM"
    exit 1
fi
echo "testes: ok"
