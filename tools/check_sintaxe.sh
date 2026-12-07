#!/bin/sh
# Checagem de sintaxe no PC (stubs em tools/stubs/) + harness de dados.
# Uso: sh tools/check_sintaxe.sh
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
for f in source/main.c source/sprite.c source/pokedex.c source/dados_extra.c source/lodepng.c; do
    echo "--- $f"
    gcc -fsyntax-only -std=gnu11 -Wall -I tools/stubs -I source "$f"
done
echo "== harness de dados =="
gcc -std=gnu11 -Wall -I tools/stubs -I source tools/check_data.c -o /tmp/check_data
/tmp/check_data
echo "OK"
