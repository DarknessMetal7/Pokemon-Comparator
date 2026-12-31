#!/bin/sh
# Checagem de sintaxe no PC (stubs em tools/stubs/) + harness de dados.
# Uso: sh tools/check_sintaxe.sh
set -e
cd "$(dirname "$0")/.."
echo "== sintaxe (gcc -fsyntax-only, stubs) =="
for f in source/main.c source/sprite.c source/bgm.c source/logo_som.c source/pokedex.c source/dados_extra.c source/lodepng.c; do
    echo "--- $f"
    gcc -fsyntax-only -std=gnu11 -Wall -I tools/stubs -I source "$f"
done
echo "== harness de dados =="
gcc -std=gnu11 -Wall -I tools/stubs -I source tools/check_data.c -o /tmp/check_data
/tmp/check_data
# Som oficial da logo (riff aprovado 2026-12-29): embutido
# 22050 Hz, toca na logo, para antes da BGM, falha silenciosa.
python3 -c "
main=open('source/main.c').read(); som=open('source/logo_som.c').read(); dados=open('source/logo_som_data.h').read()
assert 'logo_som_tocar();' in main and 'logo_som_parar();' in main
assert main.index('logo_som_tocar();') < main.index('logo_som_parar();')
assert 'LOGO_SOM_VOLUME 0.55f' in som and 'ndspExit();' in som
assert 'dspfirm.cdc' in som and '22050 Hz' in dados
efeito=open('source/logo_efeito.h').read()
assert 'logo_efeito_escala' in main and 'logo_efeito_alfa' in main and 'logo_efeito_brilho' in main
assert '0.958f' in efeito and 'escala > 1.0f ? 1.0f' in efeito
print('  ok som/efeito da logo: riff, fade/zoom/brilho, parar antes da BGM')
"
echo "OK"

# Intro desenvolvedora (2026-12-30): etapa "Team Darkness Metal
# Apresenta" (90 quadros) antes da logo com riff; intro inteira
# NAO pulavel (botao/toque consumido), HOME via aptMainLoop.
python3 -c "
main=open('source/main.c').read(); efeito=open('source/logo_efeito.h').read()
assert 'LOGO_APRESENTA_QUADROS 90' in efeito and 'logo_apresenta_alfa' in main
assert main.index('\"Apresenta\"') < main.index('logo_som_tocar();')
assert 'hidKeysDown() != 0) break' not in main and 'para pular' not in main
print('  ok intro: Apresenta 90q + logo 144q nao pulavel, riff depois do texto')
"
