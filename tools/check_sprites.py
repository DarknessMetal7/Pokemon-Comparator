#!/usr/bin/env python3
"""Conferencia dos sprites embutidos do Pokemon Comparator.

Uso: python3 tools/check_sprites.py
Confere: tools/sprites.zip com 1.025 especies + 289 formas (297
formas na tabela; faltam exatamente 284-291, montarias Koraidon/
Miraidon sem sprite na fonte), PNGs 96x96 validos, carregador com
bswap32 e caminho de formas, fallback para a especie base no
main.c, sem contorno vermelho/texto de vitrine, build.yml sem
cache da pasta tools (restaurava o zip antigo), RSF 64MB e BGM em
loop de hardware com silencio sem dspfirm.
"""
import struct
import sys
import zipfile
from pathlib import Path

BASE = Path(__file__).resolve().parents[1]
FALTANTES = set(range(284, 292))  # montarias Koraidon/Miraidon


def falhar(msg):
    print("FALHOU:", msg)
    sys.exit(1)


def ler(rel):
    return (BASE / rel).read_text(encoding="utf-8", errors="replace")


def main():
    z = zipfile.ZipFile(BASE / "tools/sprites.zip")
    nomes = [n for n in z.namelist() if n.endswith(".png")]
    especies = sorted(n for n in nomes if "/formas/" not in n)
    formas = sorted(n for n in nomes if "/formas/" in n)
    if especies != ["sprites/%04d.png" % i for i in range(1, 1026)]:
        falhar("especies no zip != 0001..1025 (%d)" % len(especies))
    esperado = ["sprites/formas/%03d.png" % i
                for i in range(297) if i not in FALTANTES]
    if formas != esperado:
        falhar("formas no zip != 289 esperadas (faltantes 284-291): %d"
               % len(formas))
    for n in nomes:
        dados = z.read(n)
        if dados[:8] != b"\x89PNG\r\n\x1a\n":
            falhar("%s nao e PNG" % n)
        w, h = struct.unpack(">II", dados[16:24])
        if (w, h) != (96, 96):
            falhar("%s e %dx%d, esperado 96x96" % (n, w, h))
    print("OK: zip com 1025 especies + 289/297 formas (faltam 284-291),"
          " todos PNG 96x96")

    sprite_c = ler("source/sprite.c")
    for trecho in ("__builtin_bswap32", "GPU_LINEAR",
                   'SPRITE_ROMFS_DIR "/formas/%03d.png"',
                   'SPRITE_DIR "/formas/%03d.png"',
                   "sprite_carregar_forma_reduzido"):
        if trecho not in sprite_c:
            falhar("sprite.c sem %s" % trecho)
    print("OK: sprite.c corrige canais (bswap32), formas SD -> romfs")

    main_c = ler("source/main.c")
    for trecho in ("sprite_carregar_forma(", "sprite_carregar_forma_reduzido(",
                   "spriteGrandeForma", "sprLadoEhBase",
                   "envIsHomebrew()", "aptJumpToHomeMenu()"):
        if trecho not in main_c:
            falhar("main.c sem %s" % trecho)
    for proibido in ("[Vitrine]", "VITRINE", "moldura(x, y, GRADE_CELL_W, GRADE_CELL_H, COL_RED"):
        if proibido in main_c:
            falhar("main.c com texto/contorno proibido: %s" % proibido)
    print("OK: main.c usa sprite da forma (grade/previa/lados), START"
          " protegido no HBL, sem vitrine/contorno vermelho")

    build = ler(".github/workflows/build.yml")
    if "uses: actions/cache" in build:
        falhar("build.yml com actions/cache (restaurava tools/ antigo)")
    for trecho in ('test "$(ls romfs/sprites/formas/*.png | wc -l)" -eq 289',
                   "/usr/local/bin/bannertool", "test -f romfs/bgm.wav"):
        if trecho not in build:
            falhar("build.yml sem %s" % trecho)
    print("OK: build.yml sem cache de tools/, confere 289 formas e bgm.wav")

    if "SystemMode: 64MB" not in ler("PokemonComparatorReal.rsf"):
        falhar("RSF sem SystemMode: 64MB")
    bgm = ler("source/bgm.c")
    for trecho in ("looping = true", "dspfirm.cdc", "ndspChnWaveBufAdd"):
        if trecho not in bgm:
            falhar("bgm.c sem %s" % trecho)
    print("OK: RSF 64MB (todos os modelos), BGM loop de hardware e"
          " silencio sem dspfirm")
    print("Tudo certo.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
