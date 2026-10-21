#!/bin/sh
# Roda todos os testes. Cada PR deve manter este script verde.
# TODO (issue #22): executar casos de tests/casos e comparar com o esperado.
set -e
./bin/lfa --selftest
echo "testes: ok"
