#!/bin/sh
# Exercita os modos de entrada da issue #15 pelo menu real.
set -eu
BIN="${BIN_DIR:-bin}"
LFA="$BIN/lfa"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

# Os testes usam a mesma interface do usuario, inclusive sob ASan/Valgrind.
menu() {
    printf '%s\n' "$@" | ${RUNNER:-} "$LFA" > "$TMP/saida" 2>&1
}

# Exemplo com gabarito conferido pela linguagem "termina em ab".
menu 1 exemplos/afn_exemplo.json T 0 a exemplos/palavras.txt 0
sed -n 's/.*\(".*" -> \(ACEITA\|REJEITADA\)\).*/\1/p; /[0-9][0-9]* aceitas, [0-9][0-9]* rejeitadas/p' \
    "$TMP/saida" > "$TMP/obtido"
diff -u tests/casos/palavras.esperado "$TMP/obtido"

# Terminal: Enter e epsilon; :sair encerra, mas "0" e palavra invalida.
menu 1 exemplos/afn_exemplo.json T 0 t '' ab 0 :sair 0
grep -qF 'Palavra (vazia = epsilon, :sair para sair): REJEITADA' "$TMP/saida"
grep -qF 'Palavra (vazia = epsilon, :sair para sair): ACEITA' "$TMP/saida"
grep -qF "Aviso: simbolo '0' fora do alfabeto." "$TMP/saida"

# EOF no terminal e uma entrada normal, sem laço infinito.
menu 1 exemplos/afn_exemplo.json T 0 t ab
grep -qF 'ACEITA' "$TMP/saida"

# Arquivo vazio, CRLF, ultima linha sem newline e arquivo inexistente.
: > "$TMP/vazio.txt"
menu 1 exemplos/afn_exemplo.json T 0 a "$TMP/vazio.txt" 0
grep -qF '0 aceitas, 0 rejeitadas' "$TMP/saida"
printf 'ab\r\n\r\naab' > "$TMP/crlf.txt"
menu 1 exemplos/afn_exemplo.json T 0 a "$TMP/crlf.txt" 0
grep -qF '"ab" -> ACEITA' "$TMP/saida"
grep -qF '"" -> REJEITADA' "$TMP/saida"
grep -qF '"aab" -> ACEITA' "$TMP/saida"
grep -qF '2 aceitas, 1 rejeitadas' "$TMP/saida"
menu 1 exemplos/afn_exemplo.json T 0 a "$TMP/inexistente.txt" 0
grep -qF 'nao foi possivel abrir o arquivo de palavras' "$TMP/saida"

# Linha longa e consumida uma unica vez; a seguinte nao se perde.
awk 'BEGIN { for (i = 0; i < 1100; i++) printf "a"; print ""; print "ab" }' > "$TMP/longa.txt"
menu 1 exemplos/afn_exemplo.json T 0 a "$TMP/longa.txt" 0
grep -qF 'Aviso: palavra truncada para 1023 caracteres.' "$TMP/saida"
grep -qF '"ab" -> ACEITA' "$TMP/saida"
grep -qF '1 aceitas, 1 rejeitadas' "$TMP/saida"
awk 'BEGIN { for (i = 0; i < 1023; i++) printf "a" }' > "$TMP/limite.txt"
printf '\r\nab\n' >> "$TMP/limite.txt"
menu 1 exemplos/afn_exemplo.json T 0 a "$TMP/limite.txt" 0
! grep -qF 'palavra truncada' "$TMP/saida"
grep -qF '"ab" -> ACEITA' "$TMP/saida"
grep -qF '1 aceitas, 1 rejeitadas' "$TMP/saida"

# AFD e AFN-lambda usam os mesmos modos e a mesma funcao aceita().
menu 1 exemplos/afn_exemplo.json 4 0 n T 1 t ab :sair 0
grep -qF 'ACEITA' "$TMP/saida"
printf 'ab\nabb\n' > "$TMP/lambda.txt"
menu 1 exemplos/quadro_exemplo.json T 0 a "$TMP/lambda.txt" 0
grep -qF '"ab" -> ACEITA' "$TMP/saida"
grep -qF '"abb" -> REJEITADA' "$TMP/saida"

printf '%-28s %s\n' 'tests/test_simula_modes.sh' 'ok'
