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

# Linha de resultado "  <palavra>   <ACEITA|REJEITADA>[  (nota)]" (regex ERE na palavra).
res() {
    grep -qE "^  $1 +$2( |\$)" "$TMP/saida" || { echo "  FALHOU tests/test_simula_modes.sh: faltou '$1 -> $2'"; cat "$TMP/saida"; exit 1; }
}
conta() {
    grep -cE "^  $1 +$2( |\$)" "$TMP/saida" || true
}

# Exemplo com gabarito conferido pela linguagem "termina em ab".
# (com 1 automato so em memoria, T usa ele direto, sem pedir indice)
menu 1 exemplos/afn_exemplo.json T a exemplos/palavras.txt 0
grep -E '^  .* +(ACEITA|REJEITADA)$|^Total: ' "$TMP/saida" > "$TMP/obtido"
diff -u tests/casos/palavras.esperado "$TMP/obtido"

# Terminal: cabecalho uma vez so, prompt curto e resposta em coluna logo abaixo da palavra.
# Enter e epsilon; :sair encerra, mas "0" e palavra invalida (aviso curto na mesma linha).
menu 1 exemplos/afn_exemplo.json T t '' ab 0 :sair 0
test "$(grep -cF 'Enter, & ou ε = palavra vazia · :sair para voltar' "$TMP/saida")" -eq 1
grep -qF 'Alfabeto {a, b}' "$TMP/saida"
test "$(grep -c '^> ' "$TMP/saida")" -eq 4
res '\(vazia\)' REJEITADA
res 'ab' ACEITA
grep -qE "^  0 +REJEITADA  \(símbolo '0' fora do alfabeto\)$" "$TMP/saida"
grep -qF 'Total: 3 palavras · 1 aceita · 2 rejeitadas' "$TMP/saida"

# Terminal: "&", "ε" e "λ" sozinhos tambem sao a palavra vazia (sem aviso de simbolo).
# afd_par_a aceita a vazia; afn_exemplo nao.
menu 1 exemplos/afd_par_a.json T t '&' 'ε' 'λ' a :sair 0
res '& \(vazia\)' ACEITA
res 'ε \(vazia\)' ACEITA
res 'λ \(vazia\)' ACEITA
res 'a' REJEITADA
! grep -qF 'fora do alfabeto' "$TMP/saida"
menu 1 exemplos/afn_exemplo.json T t '&' 'ε' :sair 0
test "$(conta '(&|ε) \(vazia\)' REJEITADA)" -eq 2
# "&a" e "ε" no meio da palavra nao sao vazios: continuam simbolos fora do alfabeto.
menu 1 exemplos/afd_par_a.json T t '&a' :sair 0
grep -qE "^  &a +REJEITADA  \(símbolo '&' fora do alfabeto\)$" "$TMP/saida"

# Arquivo: linha so com "&" ou "ε" = palavra vazia.
printf '&\nε\n\naa\na\n' > "$TMP/vazias.txt"
menu 1 exemplos/afd_par_a.json T a "$TMP/vazias.txt" 0
res '& \(vazia\)' ACEITA
res 'ε \(vazia\)' ACEITA
res '\(vazia\)' ACEITA
grep -qF 'Total: 5 palavras · 4 aceitas · 1 rejeitada' "$TMP/saida"
! grep -qF 'fora do alfabeto' "$TMP/saida"

# EOF no terminal e uma entrada normal, sem laço infinito.
menu 1 exemplos/afn_exemplo.json T t ab
res 'ab' ACEITA

# Arquivo vazio, CRLF, ultima linha sem newline e arquivo inexistente.
: > "$TMP/vazio.txt"
menu 1 exemplos/afn_exemplo.json T a "$TMP/vazio.txt" 0
grep -qF 'Total: 0 palavras · 0 aceitas · 0 rejeitadas' "$TMP/saida"
printf 'ab\r\n\r\naab' > "$TMP/crlf.txt"
menu 1 exemplos/afn_exemplo.json T a "$TMP/crlf.txt" 0
res 'ab' ACEITA
res '\(vazia\)' REJEITADA
res 'aab' ACEITA
grep -qF 'Total: 3 palavras · 2 aceitas · 1 rejeitada' "$TMP/saida"
menu 1 exemplos/afn_exemplo.json T a "$TMP/inexistente.txt" 0
grep -qF 'não foi possível abrir o arquivo de palavras' "$TMP/saida"

# Linha longa e consumida uma unica vez; a seguinte nao se perde.
awk 'BEGIN { for (i = 0; i < 1100; i++) printf "a"; print ""; print "ab" }' > "$TMP/longa.txt"
menu 1 exemplos/afn_exemplo.json T a "$TMP/longa.txt" 0
grep -qF '(cortada em 1023 caracteres)' "$TMP/saida"
res 'ab' ACEITA
grep -qF 'Total: 2 palavras · 1 aceita · 1 rejeitada' "$TMP/saida"
awk 'BEGIN { for (i = 0; i < 1023; i++) printf "a" }' > "$TMP/limite.txt"
printf '\r\nab\n' >> "$TMP/limite.txt"
menu 1 exemplos/afn_exemplo.json T a "$TMP/limite.txt" 0
! grep -qF 'cortada em' "$TMP/saida"
res 'ab' ACEITA
grep -qF 'Total: 2 palavras · 1 aceita · 1 rejeitada' "$TMP/saida"

# AFD e AFN-lambda usam os mesmos modos e a mesma funcao aceita().
menu 1 exemplos/afn_exemplo.json 4 n T 1 t ab :sair 0
res 'ab' ACEITA
printf 'ab\nabb\n' > "$TMP/lambda.txt"
menu 1 exemplos/quadro_exemplo.json T a "$TMP/lambda.txt" 0
res 'ab' ACEITA
res 'abb' REJEITADA

printf '%-28s %s\n' 'tests/test_simula_modes.sh' 'ok'
