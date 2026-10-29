#!/bin/sh
# Fuzz simples do parser .txt (issue #24): gera arquivos estranhos a partir de exemplos/
# e carrega cada um com "bin/lfa --mostra". Devolver erro (exit 1) e ok; o que NAO pode
# acontecer: crash (sinal), exit != 0/1 ou mensagem de sanitizer ("ERROR: AddressSanitizer",
# "runtime error"). Uso: sh tests/fuzz_parser.sh [N]   (N = qtd. de arquivos aleatorios/mutados)
# BIN_DIR escolhe o binario (padrao bin; "make test-asan" usa bin/asan).
N="${1:-60}"
BIN="${BIN_DIR:-bin}"
LFA="$BIN/lfa"
DIR=bin/fuzz
SAIDA="$DIR/saida.txt"
total=0
falhou=0
T=""
command -v timeout > /dev/null && T="timeout 10"   # laco infinito no parser conta como falha

rm -rf "$DIR"; mkdir -p "$DIR"

# Carrega o arquivo $1 e confere que nao crashou nem acionou sanitizer/valgrind.
roda() {
    total=$((total + 1))
    $T $RUNNER "$LFA" --mostra "$1" > "$SAIDA" 2>&1
    rc=$?
    if [ "$rc" -gt 1 ] || grep -q -e "Sanitizer" -e "runtime error" -e "ERROR SUMMARY: [^0]" -e "uninitialised" "$SAIDA"; then
        echo "  FALHOU tests/fuzz_parser.sh: $1 (exit $rc)"
        head -n 20 "$SAIDA"
        falhou=1
    fi
}

# Escreve $1 vezes o caractere $2 (sem quebra de linha).
repete() { awk -v n="$1" -v c="$2" 'BEGIN { while (i++ < n) printf "%s", c }'; }

# Escreve "pfx0 pfx1 ... pfx(n-1)" separado por espaco, com $3 caracteres extras no nome.
lista() { awk -v n="$1" -v p="$2" 'BEGIN { for (i = 0; i < n; i++) printf "%s%d%s", p, i, i < n - 1 ? " " : "" }'; }

# 1) arquivos vazios ou so com "lixo branco"
: > "$DIR/vazio.txt"
printf '\n\n\n' > "$DIR/so_quebras.txt"
printf '   \t  \n# so comentario\n' > "$DIR/so_comentario.txt"
printf 'alfabeto: a b\r\nestados: q0\r\niniciais: q0\r\nfinais:\r\ntransicoes:\r\nq0 a q0\r\n' > "$DIR/crlf.txt"
printf ':::\n::\n:\n' > "$DIR/dois_pontos.txt"

# 2) linhas gigantes (> 4096) em cada posicao, com e sem quebra final
for chave in alfabeto estados iniciais finais transicoes; do
    { printf '%s: ' "$chave"; repete 5000 a; printf '\n'; } > "$DIR/gigante_$chave.txt"
done
{ printf 'alfabeto: a\nestados: q0\niniciais: q0\nfinais: q0\ntransicoes:\nq0 a '; repete 9000 q; } > "$DIR/gigante_trans.txt"
{ repete 4095 a; } > "$DIR/linha_4095.txt"
{ repete 4096 a; } > "$DIR/linha_4096.txt"
{ printf 'alfabeto: a\n'; repete 4200 '#'; printf '\n'; } > "$DIR/gigante_comentario.txt"

# 3) limites: 65+ estados, 17+ simbolos, nomes de 32+ caracteres
for n in 63 64 65 70 200; do
    { echo "alfabeto: a"; echo "estados: $(lista $n s)"; echo "iniciais: s0"; echo "finais: s1"
      echo "transicoes:"; echo "s0 a s1"; } > "$DIR/estados_$n.txt"
done
for n in 15 16 17 40; do
    { echo "alfabeto: $(awk -v n=$n 'BEGIN { for (i = 0; i < n; i++) printf "%c ", 65 + i }')"
      printf 'estados: q0\niniciais: q0\nfinais: q0\ntransicoes:\nq0 A q0\n'; } > "$DIR/simbolos_$n.txt"
done
for n in 31 32 33 100; do
    nome=$(repete $n x)
    printf 'alfabeto: a\nestados: %s q1\niniciais: %s\nfinais: q1\ntransicoes:\n%s a q1\n' "$nome" "$nome" "$nome" > "$DIR/nome_$n.txt"
done
# transicao com muitos destinos repetidos (todos os 64 estados, varias vezes)
{ echo "alfabeto: a"; echo "estados: $(lista 64 s)"; echo "iniciais: s0"; echo "finais: s63"
  echo "transicoes:"; echo "s0 a $(lista 64 s) $(lista 64 s)"; } > "$DIR/destinos_repetidos.txt"

# 4) para cada exemplo: truncado, linhas embaralhadas/duplicadas, cabecalhos fora de ordem, bytes trocados
# Com N < 20 (amostra rapida, ex.: valgrind), usa 2 exemplos e 2 cortes para nao multiplicar por 400.
if [ "$N" -lt 20 ]; then
    EXEMPLOS="exemplos/afn_exemplo.txt exemplos/multi_inicial.txt"
    CORTES="1 13"
else
    EXEMPLOS="exemplos/*.txt tests/casos/*/*.txt"
    CORTES="1 2 3 5 8 13 21 34 55 89"
fi
for ex in $EXEMPLOS; do
    b=$(echo "$ex" | tr '/' '_')
    tam=$(wc -c < "$ex")
    for k in $CORTES; do
        [ "$k" -lt "$tam" ] && head -c "$k" "$ex" > "$DIR/trunc_${k}_$b"
    done
    head -c $((tam / 2)) "$ex" > "$DIR/meio_$b"
    awk 'BEGIN { srand(7) } { print rand() "\t" $0 }' "$ex" | sort -n | cut -f2- > "$DIR/embaralhado_$b"
    { tail -n +2 "$ex"; head -n 1 "$ex"; } > "$DIR/rotacionado_$b"
    { tac "$ex"; } > "$DIR/invertido_$b"
    cat "$ex" "$ex" > "$DIR/duplicado_$b"
done

# 5) bytes aleatorios puros e exemplos com bytes sobrescritos (/dev/urandom)
i=0
while [ "$i" -lt "$N" ]; do
    head -c $((i * 37 % 5000 + 1)) /dev/urandom > "$DIR/rand_$i.bin"
    ex=$(ls exemplos/*.txt | awk -v n="$i" '{ a[NR] = $0 } END { print a[n % NR + 1] }')
    cp "$ex" "$DIR/mut_$i.txt"
    for j in 1 2 3 4 5 6; do
        pos=$(( ($(od -An -N2 -tu2 /dev/urandom) + 0) % $(wc -c < "$ex") ))
        head -c 1 /dev/urandom | dd of="$DIR/mut_$i.txt" bs=1 seek="$pos" conv=notrunc 2> /dev/null
    done
    i=$((i + 1))
done

for f in "$DIR"/*.txt "$DIR"/*.bin; do roda "$f"; done

if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/fuzz_parser.sh" "FALHOU (arquivos em $DIR)"; exit 1; fi
rm -rf "$DIR"
printf '%-28s %s\n' "tests/fuzz_parser.sh" "ok ($total arquivos)"
