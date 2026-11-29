#!/bin/sh
# Fuzz simples do parser JSON (issue #24): gera arquivos estranhos a partir dos .json de exemplos/
# e tests/casos/ e carrega cada um com "bin/lfa --mostra". Devolver erro (exit 1) e ok; o que NAO
# pode acontecer: crash (sinal), exit != 0/1 ou mensagem de sanitizer ("ERROR: AddressSanitizer",
# "runtime error"). Uso: sh tests/fuzz_parser.sh [N]   (N = qtd. de arquivos aleatorios/mutados)
# BIN_DIR escolhe o binario (padrao bin; "make test-asan" usa bin/asan).
# Todos os arquivos gerados terminam em .json: outras extensoes sao recusadas antes do parser.
N="${1:-60}"
BIN="${BIN_DIR:-bin}"
LFA="$BIN/lfa"
DIR=bin/fuzz
SAIDA="$DIR/saida.log"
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

# Escreve $1 vezes o texto $2 (sem quebra de linha).
repete() { awk -v n="$1" -v c="$2" 'BEGIN { while (i++ < n) printf "%s", c }'; }

# Escreve "pfx0", "pfx1", ..., "pfx(n-1)" como lista de strings JSON (sem os colchetes).
lista() { awk -v n="$1" -v p="$2" 'BEGIN { for (i = 0; i < n; i++) printf "\"%s%d\"%s", p, i, i < n - 1 ? ", " : "" }'; }

# Automato minimo valido com os campos dados (alfabeto, estados, iniciais, finais, transicoes).
automato() {
    printf '{\n  "f": {\n    "alfabeto": [%s],\n    "estados": [%s],\n' "$1" "$2"
    printf '    "estados-iniciais": [%s],\n    "estados-finais": [%s],\n    "transicoes": [%s]\n  }\n}\n' "$3" "$4" "$5"
}

# 1) arquivos vazios, so "lixo branco", so pontuacao ou JSON de outro formato
: > "$DIR/vazio.json"
printf '\n\n\n' > "$DIR/so_quebras.json"
printf '   \t  \n# so comentario\n// outro\n' > "$DIR/so_comentario.json"
printf '{}' > "$DIR/objeto_vazio.json"
printf '[]' > "$DIR/lista_raiz.json"
printf '{"a": {}}' > "$DIR/automato_vazio.json"
printf ':::,,,{{{[[[' > "$DIR/pontuacao.json"
printf '{"a": {"alfabeto": 1}}' > "$DIR/numero.json"
printf '{"a": {"alfabeto": ["a\\' > "$DIR/escape_no_fim.json"
printf '{"a": {"alfabeto": ["a\n"]}}' > "$DIR/quebra_em_string.json"
printf '{"a": {"alfabeto": ["a"]' > "$DIR/sem_fechar.json"
automato '"a"' '"q0"' '"q0"' '"q0"' '["q0","q0","a"]' | sed 's/$/\r/' > "$DIR/crlf.json"
{ automato '"a"' '"q0"' '"q0"' '"q0"' ''; printf 'lixo'; } > "$DIR/lixo_apos_fim.json"

# 2) tokens e arquivos gigantes
for chave in alfabeto estados estados-iniciais estados-finais; do
    { printf '{"g": {"%s": ["' "$chave"; repete 5000 a; printf '"]}}\n'; } > "$DIR/gigante_$chave.json"
done
{ printf '{"'; repete 5000 n; printf '": {}}\n'; } > "$DIR/gigante_nome.json"
{ printf '{"g": {"transicoes": [["'; repete 600 q; printf '", "q0", "a"]]}}\n'; } > "$DIR/gigante_trans.json"
{ printf '{"g": {"'; repete 5000 '[' ; printf '\n'; } > "$DIR/colchetes.json"
{ printf '# '; repete 9000 '#'; printf '\n{}\n'; } > "$DIR/gigante_comentario.json"
# mais transicoes do que o parser guarda (MAX_JSON_TRANS = 16384)
trans=$(awk 'BEGIN { for (i = 0; i < 16500; i++) printf "[\"q0\",\"q0\",\"a\"]%s", i < 16499 ? "," : "" }')
automato '"a"' '"q0"' '"q0"' '"q0"' "$trans" > "$DIR/muitas_transicoes.json"
# arquivo acima do buffer de 2 MB
{ printf '{"g": {"alfabeto": ["a"]}}\n#'; repete 2200000 x; printf '\n'; } > "$DIR/arquivo_3mb.json"

# 3) limites: 257+ estados, 33+ simbolos (e os limites antigos 64/16), nomes de 32+ caracteres,
#    muitos automatos
for n in 63 64 65 70 200 255 256 257 300; do
    automato '"a"' "$(lista $n s)" '"s0"' '"s1"' '["s0","s1","a"]' > "$DIR/estados_$n.json"
done
for n in 15 16 17 31 32 33 40; do
    alfa=$(awk -v n=$n 'BEGIN { for (i = 0; i < n; i++) printf "\"%c\"%s", 65 + i, i < n - 1 ? ", " : "" }')
    automato "$alfa" '"q0"' '"q0"' '"q0"' '["q0","q0","A"]' > "$DIR/simbolos_$n.json"
done
for n in 31 32 33 100; do
    nome=$(repete $n x)
    automato '"a"' "\"$nome\", \"q1\"" "\"$nome\"" '"q1"' "[\"$nome\",\"q1\",\"a\"]" > "$DIR/nome_$n.json"
done
# transicoes de s0 para todos os 256 estados, duas vezes cada (com lambda "λ" e "ε" tambem)
trans=$(awk 'BEGIN { for (k = 0; k < 2; k++) for (i = 0; i < 256; i++) printf "%s[\"s0\",\"s%d\",\"a\"]", (k || i) ? "," : "", i }')
automato '"a"' "$(lista 256 s)" '"s0"' '"s255"' "$trans" > "$DIR/destinos_repetidos.json"
automato '"a"' '"q0", "q1"' '"q0"' '"q1"' '["q0","q1","λ"],["q1","q0","ε"],["q0","q0","λλ"]' > "$DIR/lambda_utf8.json"
# variacoes de formato: descricao, estado-inicial singular, palavras-teste na raiz
printf '{"a": {"descricao": "%s", "alfabeto": ["a"], "estados": ["q"], "estado-inicial": "q", "estados-finais": [], "transicoes": []}, "palavras-teste": {"aceitas": [], "rejeitadas": [""]}}\n' "$(repete 400 d)" > "$DIR/variacoes.json"
printf '{"palavras-teste": {}, "palavras-teste": {}}\n' > "$DIR/pt_raiz_so.json"
for n in 32 64 65 100; do
    awk -v n=$n 'BEGIN { printf "{"; for (i = 0; i < n; i++) printf "%s\"a%d\": {\"alfabeto\": [\"a\"], \"estados\": [\"q\"], \"estados-iniciais\": [\"q\"], \"estados-finais\": [], \"transicoes\": []}", i ? "," : "", i; print "}" }' > "$DIR/automatos_$n.json"
done

# 4) para cada exemplo: truncado, linhas embaralhadas/duplicadas, rotacionado, invertido
# Com N < 20 (amostra rapida, ex.: valgrind), usa 2 exemplos e 2 cortes para nao multiplicar por 400.
if [ "$N" -lt 20 ]; then
    EXEMPLOS="exemplos/afn_exemplo.json exemplos/varios_automatos.json"
    CORTES="1 13"
else
    EXEMPLOS="exemplos/*.json tests/casos/*/*.json"
    CORTES="1 2 3 5 8 13 21 34 55 89 144 233"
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
    tr -d '"' < "$ex" > "$DIR/sem_aspas_$b"
    tr '[]' '{}' < "$ex" > "$DIR/chaves_$b"
done

# 5) bytes aleatorios puros e exemplos com bytes sobrescritos (/dev/urandom)
i=0
while [ "$i" -lt "$N" ]; do
    head -c $((i * 37 % 5000 + 1)) /dev/urandom > "$DIR/rand_$i.json"
    ex=$(ls exemplos/*.json | awk -v n="$i" '{ a[NR] = $0 } END { print a[n % NR + 1] }')
    cp "$ex" "$DIR/mut_$i.json"
    for j in 1 2 3 4 5 6; do
        pos=$(( ($(od -An -N2 -tu2 /dev/urandom) + 0) % $(wc -c < "$ex") ))
        head -c 1 /dev/urandom | dd of="$DIR/mut_$i.json" bs=1 seek="$pos" conv=notrunc 2> /dev/null
    done
    i=$((i + 1))
done

for f in "$DIR"/*.json; do roda "$f"; done

if [ "$falhou" -ne 0 ]; then printf '%-28s %s\n' "tests/fuzz_parser.sh" "FALHOU (arquivos em $DIR)"; exit 1; fi
rm -rf "$DIR"
printf '%-28s %s\n' "tests/fuzz_parser.sh" "ok ($total arquivos)"
