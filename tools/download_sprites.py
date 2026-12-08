#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Baixa/prepara sprites para o Pokémon Comparator.
Os sprites dos 1025 Pokémon já vão EMBUTIDOS no app (romfs:/sprites/
— ver tools/sprites.zip); este script serve só para baixar sprites
PERSONALIZADOS, que vão no cartão SD como sobrescrita opcional em
sdmc:/3ds/PokemonComparator/sprites/ com o nome %04d.png (ex.:
0001.png = Bulbasaur). Formas usam o sprite da espécie base, então
só as 1025 espécies precisam de arquivo.

FONTES (cite sempre que redistribuir o pacote):
  - pokeapi (padrão): sprites dos jogos, redistribuídos pelo projeto
    PokeAPI — https://raw.githubusercontent.com/PokeAPI/sprites/master/
    sprites/pokemon/{dex}.png (96x96, PNG). Fonte: PokeAPI/sprites.
  - official: arte oficial da Pokédex — https://assets.pokemon.com/
    assets/cms2/img/pokedex/detail/{dex:03d}.png (475x475, PNG).
    Arte oficial Pokémon/Nintendo, para uso pessoal no seu 3DS.
NÃO rode sem --dex para baixar tudo sem querer: são 1025 arquivos.
O app funciona sem nenhum sprite (mostra um placeholder), então baixe
só os que você for usar — ex.: --dex 1-151 para Kanto.

Uso:
  python3 tools/download_sprites.py --dex 1-151
  python3 tools/download_sprites.py --dex 1,25,150 --source official
  python3 tools/download_sprites.py --dex all --dest ./sprites
  python3 tools/download_sprites.py --check --dest ./sprites
Depois copie só os PNGs que quiser sobrescrever para o SD:
sdmc:/3ds/PokemonComparator/sprites/
"""
import argparse
import concurrent.futures
import json
import os
import struct
import sys
import time
import urllib.error
import urllib.request

URLS = {
    "pokeapi": "https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/{dex}.png",
    "official": "https://assets.pokemon.com/assets/cms2/img/pokedex/detail/{dex:03d}.png",
}
UA = {"User-Agent": "PokemonComparator-sprite-tool/1.0 (uso pessoal)"}


def parse_dex(spec):
    dexes = set()
    for parte in spec.split(","):
        parte = parte.strip()
        if not parte:
            continue
        if parte == "all":
            dexes.update(range(1, 1026))
        elif "-" in parte:
            a, b = parte.split("-", 1)
            dexes.update(range(int(a), int(b) + 1))
        else:
            dexes.add(int(parte))
    ruins = [d for d in dexes if d < 1 or d > 1025]
    if ruins:
        raise SystemExit("Dex fora de 1..1025: %s" % sorted(ruins)[:10])
    return sorted(dexes)


def png_ok(path):
    try:
        with open(path, "rb") as fh:
            head = fh.read(33)
        if len(head) < 33 or head[:8] != b"\x89PNG\r\n\x1a\n":
            return False, None
        w, h = struct.unpack(">II", head[16:24])
        return True, (w, h)
    except OSError:
        return False, None


def baixar_um(dex, source, dest, force, retries):
    url = URLS[source].format(dex=dex)
    dst = os.path.join(dest, "%04d.png" % dex)
    if os.path.exists(dst) and not force:
        ok, dim = png_ok(dst)
        return dex, ("existe" if ok else "corrompido"), dim, dst
    last_err = None
    for tentativa in range(1, retries + 1):
        try:
            req = urllib.request.Request(url, headers=UA)
            with urllib.request.urlopen(req, timeout=30) as resp:
                data = resp.read()
            if len(data) < 100 or data[:8] != b"\x89PNG\r\n\x1a\n":
                return dex, "invalido", None, dst
            with open(dst, "wb") as fh:
                fh.write(data)
            ok, dim = png_ok(dst)
            return dex, ("ok" if ok else "invalido"), dim, dst
        except (urllib.error.URLError, TimeoutError, OSError) as e:
            last_err = e
            time.sleep(1.5 * tentativa)
    return dex, "falha: %s" % last_err, None, dst


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--dex", default="1-151",
                    help="1-151, 1,25,150 ou all (padrao: 1-151)")
    ap.add_argument("--source", choices=list(URLS), default="pokeapi")
    ap.add_argument("--dest", default="./sprites",
                    help="pasta de saida (no SD: sdmc:/3ds/PokemonComparator/sprites)")
    ap.add_argument("--force", action="store_true", help="baixa de novo mesmo se existir")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--check", action="store_true",
                    help="so lista quais sprites faltam, sem baixar")
    ap.add_argument("--workers", type=int, default=4)
    ap.add_argument("--retries", type=int, default=3)
    args = ap.parse_args()

    dexes = parse_dex(args.dex)
    print("Fonte: %s | %d sprites | destino: %s" % (args.source, len(dexes), args.dest))
    if args.dry_run:
        for d in dexes[:10]:
            print("  %04d.png <- %s" % (d, URLS[args.source].format(dex=d)))
        if len(dexes) > 10:
            print("  ... e mais %d" % (len(dexes) - 10))
        return 0

    os.makedirs(args.dest, exist_ok=True)
    if args.check:
        faltam = []
        for d in dexes:
            ok, _ = png_ok(os.path.join(args.dest, "%04d.png" % d))
            if not ok:
                faltam.append(d)
        print("Faltam %d de %d sprites." % (len(faltam), len(dexes)))
        if faltam:
            print("Faltando: %s" % ", ".join("%04d" % d for d in faltam[:50]))
            if len(faltam) > 50:
                print("... e mais %d" % (len(faltam) - 50))
        return 0 if not faltam else 1

    resultados = {"ok": 0, "existe": 0, "falha": 0, "invalido": 0, "corrompido": 0}
    manifesto = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.workers) as ex:
        futs = {ex.submit(baixar_um, d, args.source, args.dest, args.force, args.retries): d
                for d in dexes}
        for fut in concurrent.futures.as_completed(futs):
            dex, status, dim, dst = fut.result()
            chave = status.split(":")[0]
            resultados[chave] = resultados.get(chave, 0) + 1
            if status.startswith("ok") or status == "existe":
                manifesto[dex] = {"arquivo": os.path.basename(dst),
                                  "fonte": args.source,
                                  "dimensoes": list(dim) if dim else None}
            elif not status.startswith("existe"):
                print("  %04d: %s" % (dex, status))
    with open(os.path.join(args.dest, "manifest.json"), "w", encoding="utf-8") as fh:
        json.dump({"fonte": args.source, "sprites": manifesto}, fh, indent=2)
    with open(os.path.join(args.dest, "manifest.txt"), "w", encoding="utf-8") as fh:
        fh.write("Fonte dos sprites: %s\n" % args.source)
        fh.write("Sprites validos: %d de %d\n" % (len(manifesto), len(dexes)))
        for dex in sorted(manifesto):
            fh.write("%04d.png\n" % dex)
    print("Resumo: %s" % resultados)
    print("Manifesto em %s" % os.path.join(args.dest, "manifest.json"))
    print("Copie a pasta para o SD: sdmc:/3ds/PokemonComparator/sprites/")
    return 0 if resultados.get("falha", 0) == 0 and resultados.get("invalido", 0) == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
