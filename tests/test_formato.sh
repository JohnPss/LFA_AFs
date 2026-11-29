#!/bin/sh
# Variacoes do formato de entrada e da saida: "descricao" na listagem/tabela/exportacao,
# descricoes geradas pelas operacoes, tabela alinhada com nomes UTF-8 ("∅"),
# "estado-inicial" singular, lambda "λ"/"ε" e "palavras-teste" fora do automato.
# Chamado por tests/run_tests.sh, a partir da raiz do repo.
falhou=0
BIN="${BIN_DIR:-bin}"
LFA="$BIN/lfa"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
SAIDA="$TMP/saida"
T=""
command -v timeout > /dev/null && T="timeout 30"
[ -n "$RUNNER" ] && command -v timeout > /dev/null && T="timeout 120"
export LFA_SAIDA="$TMP/out"

tem() {
    grep -qF -- "$1" "$SAIDA" || { echo "  FALHOU tests/test_formato.sh: faltou \"$1\""; falhou=1; }
}
nao_tem() {
    ! grep -qF -- "$1" "$SAIDA" || { echo "  FALHOU tests/test_formato.sh: nao devia ter \"$1\""; falhou=1; }
}
# Alguma linha da saida contem todos os trechos dados (colunas da listagem)?
linha() {
    filtro=$(cat "$SAIDA")
    for trecho in "$@"; do filtro=$(printf '%s\n' "$filtro" | grep -F -- "$trecho"); done
    [ -n "$filtro" ] || { echo "  FALHOU tests/test_formato.sh: nenhuma linha com: $*"; falhou=1; }
}
menu() {
    printf '%s\n' "$@" | $T $RUNNER "$LFA" > "$SAIDA" 2>&1 || { echo "  FALHOU tests/test_formato.sh: menu saiu com erro"; falhou=1; }
    if grep -q -e "Sanitizer" -e "runtime error" -e "ERROR SUMMARY: [^0]" "$SAIDA"; then
        echo "  FALHOU tests/test_formato.sh: erro de sanitizer/valgrind"; falhou=1
    fi
}
mostra() {
    $T $RUNNER "$LFA" --mostra "$1" > "$SAIDA" 2>&1 || { echo "  FALHOU tests/test_formato.sh: --mostra $1 falhou"; falhou=1; }
}

# 1) descricao na listagem, no cabecalho e nas descricoes geradas; exportacao preserva.
#    Listagem: nome, descricao (cortada com "…" se nao couber em 80 colunas) e "tipo · estados".
menu 1 exemplos/com_descricao.json  6 0 0 n  4 1 s afd.json  9 0 n  L  M 0  0
linha " 0  termina_b" "Palavras que terminam com b" "AFD · 2 estados"
linha " 1  afn_subconjuntos" "Começa e termina com \"a\" — AFN" "AFN · 3 estados"
linha " 2  afd_uniao([0], [0])" "União de Palavras que" "…" "AFD · 2 estados"
linha " 3  afn_para_afd([1])" "AFD de Começa e termina" "AFD · 4 estados"
linha " 4  afd_complemento([0])" "Complemento de Palavras" "AFD · 2 estados"
tem "[0] termina_b — Palavras que terminam com b"
tem "[2] afd_uniao([0], [0]) — União de Palavras que terminam com b e Palavras que"
# a descricao aparece uma vez so no cabecalho (sem repetir em "Descrição:" logo abaixo)
nao_tem "Descrição:"
grep -qF '"descricao": "AFD de Começa e termina com \"a\" — AFN cujo AFD tem estado ∅"' "$LFA_SAIDA/afd.json" ||
    { echo "  FALHOU tests/test_formato.sh: descricao nao exportada em afd.json"; falhou=1; }
# nada passa de 80 colunas fora das tabelas de transicao (que crescem com o automato)
# e do prompt de exportacao (que mostra a pasta $LFA_SAIDA, aqui um caminho temporario longo)
if command -v wc > /dev/null && [ "$(printf 'ε' | LC_ALL=C.UTF-8 wc -L 2>/dev/null)" = "1" ]; then
    larg=$(grep -v -e ' | ' -e 'Nome do arquivo' "$SAIDA" | LC_ALL=C.UTF-8 wc -L)
    [ "$larg" -le 80 ] || { echo "  FALHOU tests/test_formato.sh: linha com $larg colunas (> 80)"; falhou=1; }
fi
mostra "$LFA_SAIDA/afd.json"
tem "Descrição: AFD de Começa e termina com \"a\" — AFN cujo AFD tem estado ∅"

# 2) Sem descricao: listagem e tabela so com o nome (descricao gerada so nas operacoes).
menu 1 exemplos/afd_par_a.json  L  0
linha " 0  afd_par_a  AFD · 2 estados"
nao_tem "afd_par_a —"
nao_tem "Descrição:"

# 3) Tabela alinhada com "∅" (3 bytes, 1 caractere): trocando ∅ por 1 caractere ASCII,
#    todas as linhas da tabela tem o mesmo tamanho.
menu 1 exemplos/afd_incompleto.json  4 s sub.json  0
mostra "$LFA_SAIDA/sub.json"
tem "∅"
larguras=$(sed -n '/|/p' "$SAIDA" | sed 's/∅/X/g' | awk '{ print length($0) }' | sort -u | wc -l)
[ "$larguras" -eq 1 ] || { echo "  FALHOU tests/test_formato.sh: tabela desalinhada com ∅"; cat "$SAIDA"; falhou=1; }

# 4) Formato do colega: descricao + "estado-inicial" singular + "λ"/"ε" nas transicoes.
mostra exemplos/estado_inicial_singular.json
tem "Descrição: a*b* com transicao λ (formato com estado-inicial singular)"
tem "->  q0 | q0 | -  | q1"
menu 1 exemplos/estado_inicial_singular.json  P 1  0
tem "Resultado: 6/6 palavras-teste corretas."

# 5) Foto do quadro: palavras-teste fora do automato valem para o anterior.
menu 1 exemplos/quadro_professor.json  P 0  P 1  0
tem "Resultado: 4/4 palavras-teste corretas."
tem "Resultado: 6/6 palavras-teste corretas."
linha "  abab " "ACEITA      ACEITA      ok"
linha "  01 " "REJEITADA   REJEITADA   ok"

# 6) Automato grande (100 estados, 20 simbolos): carrega, minimiza e converte sem erro.
menu 1 exemplos/grande_100_estados.json  5 n  9 0 n  P 0  L  0
linha " 0  contador_100" "Quantidade de a multipla de 100" "AFD · 100 estados"
linha " 1  afd_minimiza([0])" "AFD · 100 estados"
linha " 2  afd_complemento([0])" "AFD · 100 estados"
tem "Resultado: 7/7 palavras-teste corretas."

# 7) Exportacao .dot/.jff com descricao.
menu 1 exemplos/com_descricao.json  E 0 d.dot  E 0 d.jff  0
grep -qF 'label="Palavras que terminam com b";' "$LFA_SAIDA/d.dot" ||
    { echo "  FALHOU tests/test_formato.sh: descricao fora do .dot"; falhou=1; }
grep -qF '<!-- descricao: Palavras que terminam com b -->' "$LFA_SAIDA/d.jff" ||
    { echo "  FALHOU tests/test_formato.sh: descricao fora do .jff"; falhou=1; }

# 8) Estados-par do produto saem como "(p,q)" na tabela e no .json, e o .json reimporta
#    com os mesmos nomes (parenteses e virgula sao validos em nome de estado).
menu 1 exemplos/op_a.json  1 exemplos/op_b.json  7 0 1 s inter.json  0
tem "Iniciais: (par,nao_b)"
grep -qF '"(par,nao_b)"' "$LFA_SAIDA/inter.json" ||
    { echo "  FALHOU tests/test_formato.sh: par sem parenteses em inter.json"; falhou=1; }
mostra "$LFA_SAIDA/inter.json"
tem "Iniciais: (par,nao_b)"
tem "(impar,fim_b)"

# 9) Nome curto + descricao longa com \n, \t e \r: a listagem fica em 1 linha de ate 80
#    colunas (controle vira espaco) e o .dot escapa " e \ tambem nos rotulos das setas.
menu 1 tests/casos/validos/aspas_e_controle.json  L  E d.dot  0
linha "   0  a  Descricao longa com quebra de linha, tab" "AFD incompleto · 2 estados"
tem "Usando [0] Descricao longa com quebra de linha"
if command -v wc > /dev/null && [ "$(printf 'ε' | LC_ALL=C.UTF-8 wc -L 2>/dev/null)" = "1" ]; then
    larg=$(grep -v -e ' | ' -e 'Nome do arquivo' -e 'Caminho' -e 'Salvo em' "$SAIDA" | LC_ALL=C.UTF-8 wc -L)
    [ "$larg" -le 80 ] || { echo "  FALHOU tests/test_formato.sh: linha com $larg colunas (> 80) com descricao longa"; falhou=1; }
fi
grep -qF '"q\"0" -> "q\\1" [label="\""];' "$LFA_SAIDA/d.dot" &&
    grep -qF '"q\\1" -> "q\\1" [label="\\"];' "$LFA_SAIDA/d.dot" ||
    { echo "  FALHOU tests/test_formato.sh: rotulo de seta sem escape no .dot"; cat "$LFA_SAIDA/d.dot"; falhou=1; }
grep -qF 'label="Descricao longa com quebra de linha, tab e retorno  para' "$LFA_SAIDA/d.dot" ||
    { echo "  FALHOU tests/test_formato.sh: descricao com controle no .dot"; falhou=1; }

if [ "$falhou" -ne 0 ]; then
    printf '%-28s %s\n' 'tests/test_formato.sh' 'FALHOU'
    exit 1
fi
printf '%-28s %s\n' 'tests/test_formato.sh' 'ok'
