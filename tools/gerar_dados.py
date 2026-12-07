#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Gera source/dados_extra.c/.h do Pokemon Comparator.
Fontes dos dados (todas públicas, citadas no README):
  - PokeAPI data repo (github.com/PokeAPI/pokeapi, data/v2/csv/):
    pokemon.csv (altura/peso), pokemon_moves.csv + moves.csv (learnsets),
    version_groups.csv. É o mesmo formato dos CSVs do veekun/pokedex.
  - ~/workspace/pokedex-3ds-edition/source/guias.c (projeto irmão):
    linha de evolução em pt-BR + set singles (item/natureza) por espécie.
Regras aplicadas (documentadas no README):
  - Altura/peso: forma padrão (is_default=1) de cada espécie 1..1025.
    Altura em decímetros, peso em hectogramas (como nos jogos).
  - Learnset ("TODOS os golpes"): união dos golpes do grupo de versão
    MAIS RECENTE com dados para a espécie, limitado a Legends: Z-A
    (id 30) para não pegar dados provisórios de Mega Dimension (31) e
    Champions (32). Se a espécie não tem nada até 30, usa o grupo mais
    recente que tiver. Une ainda os 4 golpes principais da tabela
    (source/pokedex.c) para a lista completa nunca contradizer a
    comparação. Ordem alfabética pelo nome do golpe (para navegar).
  - Formas usam os dados da espécie base (learnset, altura, peso,
    evolução e sugestão) - aproximação documentada no README.
Uso:
  python3 tools/gerar_dados.py [--csv-dir DIR] [--download] [--guias PATH]
  [--pokedex PATH] [--out-dir DIR]
"""
import argparse
import csv
import json
import os
import re
import sys
import urllib.request

BASE = "https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/"
CSVS = ["pokemon.csv", "pokemon_moves.csv", "moves.csv", "version_groups.csv"]
MAX_VG_PREFERIDO = 30  # legends-za; 31 mega-dimension, 32 champions (provisórios)

# Nomes oficiais com hifen (o resto usa espaco, como na tabela). A lista
# base vem de source/pokedex.c (extraida automaticamente); o resto e
# reforco para golpes que nao estao entre os 4 principais de ninguem.
EXCECOES_NOME = {
    "double-edge": "Double-Edge",
    "trick-or-treat": "Trick-or-Treat",
    "power-up-punch": "Power-Up Punch",
    "topsy-turvy": "Topsy-Turvy",
    "wake-up-slap": "Wake-Up Slap",
}


def nome_exibicao(ident):
    if ident in EXCECOES_NOME:
        return EXCECOES_NOME[ident]
    partes = ident.split("-")
    out = []
    for p in partes:
        if len(p) == 1:
            out.append(p.upper())
        elif p == "or":
            out.append("or")
        else:
            out.append(p[:1].upper() + p[1:])
    return " ".join(out)


def baixar(csv_dir):
    os.makedirs(csv_dir, exist_ok=True)
    for f in CSVS:
        dst = os.path.join(csv_dir, f)
        if os.path.exists(dst):
            print("  ja existe:", f)
            continue
        print("  baixando:", f)
        urllib.request.urlretrieve(BASE + f, dst)


def ler_csv(path):
    with open(path, newline="", encoding="utf-8") as fh:
        return list(csv.DictReader(fh))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--csv-dir", default="/tmp/veekun")
    ap.add_argument("--download", action="store_true")
    ap.add_argument("--guias", default="../../pokedex-3ds-edition/source/guias.c")
    ap.add_argument("--pokedex", default="../source/pokedex.c")
    ap.add_argument("--out-dir", default="../source")
    ap.add_argument("--report", default="dados_report.json")
    args = ap.parse_args()

    if args.download:
        baixar(args.csv_dir)
    # Os CSVs do PokeAPI foram baixados com prefixo papi_ em /tmp/veekun.
    def csv_path(nome):
        p = os.path.join(args.csv_dir, nome)
        if os.path.exists(p):
            return p
        p2 = os.path.join(args.csv_dir, "papi_" + nome)
        if os.path.exists(p2):
            return p2
        raise SystemExit("CSV nao encontrado: " + nome + " (use --download)")

    print("Lendo CSVs...")
    pokemon = ler_csv(csv_path("pokemon.csv"))
    pmoves = ler_csv(csv_path("pokemon_moves.csv"))
    moves = ler_csv(csv_path("moves.csv"))
    vgs = ler_csv(csv_path("version_groups.csv"))
    vg_nome = {int(r["id"]): r["identifier"] for r in vgs}

    # --- altura/peso (forma padrao) ---
    altura = [0] * 1026
    peso = [0] * 1026
    pid_por_dex = {}
    for r in pokemon:
        if r["is_default"] != "1":
            continue
        dex = int(r["species_id"])
        if 1 <= dex <= 1025:
            altura[dex] = int(r["height"])
            peso[dex] = int(r["weight"])
            pid_por_dex[dex] = int(r["id"])
    faltam = [d for d in range(1, 1026) if altura[d] == 0 or d not in pid_por_dex]
    if faltam:
        raise SystemExit("Sem altura/peso para dex: %s" % faltam[:10])

    # --- nomes dos golpes (excecoes com hifen tiradas de pokedex.c) ---
    txt_pokedex_pre = open(args.pokedex, encoding="utf-8").read()
    for g in set(re.findall(r'"([A-Za-z]+-[A-Za-z][A-Za-z \-]*)"', txt_pokedex_pre)):
        # So golpes: o nome aparece dentro de uma lista {"G1","G2",...}.
        ident = g.lower().replace(" ", "-")
        EXCECOES_NOME.setdefault(ident, g)
    nome_por_id = {}
    for r in moves:
        mid = int(r["id"])
        nome_por_id[mid] = nome_exibicao(r["identifier"])
    id_por_nome = {}
    for mid, nome in nome_por_id.items():
        id_por_nome.setdefault(nome, mid)

    # --- learnsets: grupo de versao mais recente POR ORDEM (a coluna
    # `order` e a cronologia; o `id` nao e: red-green/blue-japan tem
    # id 28/29 mas sao da Gen 1). Limite: Legends: Z-A (order 30),
    # para nao pegar dados provisorios de Mega Dimension (31) e
    # Champions (32). Se a especie nao tem nada ate 30, usa o grupo
    # mais recente que tiver. ---
    ordem_vg = {int(r["id"]): int(r["order"]) for r in vgs}
    grupos_por_pid = {}
    for r in pmoves:
        pid = int(r["pokemon_id"])
        vg = int(r["version_group_id"])
        grupos_por_pid.setdefault(pid, {}).setdefault(vg, set()).add(int(r["move_id"]))
    learnset = {}
    grupo_usado = {}
    for dex in range(1, 1026):
        pid = pid_por_dex[dex]
        grupos = grupos_por_pid.get(pid, {})
        if not grupos:
            learnset[dex] = set()
            grupo_usado[dex] = None
            continue
        preferidos = [g for g in grupos if ordem_vg.get(g, 99) <= MAX_VG_PREFERIDO]
        vg = max(preferidos, key=lambda g: ordem_vg.get(g, 99)) if preferidos \
            else max(grupos, key=lambda g: ordem_vg.get(g, 99))
        learnset[dex] = set(grupos[vg])
        grupo_usado[dex] = vg

    # --- une os 4 golpes principais de pokedex.c (consistencia) ---
    txt_pokedex = open(args.pokedex, encoding="utf-8").read()
    pat_poke = re.compile(
        r"\{(\d+),\"[^\"]+\",[A-Z]+,[A-Z]+,\"[^\"]*\",\"[^\"]*\",\"[^\"]*\","
        r"\d+,\d+,\d+,\d+,\d+,\d+,\s*\{([^}]*)\}\}")
    n_main = 0
    sem_id = set()
    for m in pat_poke.finditer(txt_pokedex):
        dex = int(m.group(1))
        for g in re.findall(r'"([^"]*)"', m.group(2)):
            if not g:
                continue
            mid = id_por_nome.get(g)
            if mid is None:
                sem_id.add(g)
                continue
            if mid not in learnset[dex]:
                learnset[dex].add(mid)
                n_main += 1
    if sem_id:
        print("  AVISO: golpes principais sem id em moves.csv:", sorted(sem_id))

    # Ordena cada learnset pelo nome do golpe (navegacao alfabetica).
    learn_ordenado = {}
    for dex in range(1, 1026):
        learn_ordenado[dex] = sorted(learnset[dex], key=lambda mid: nome_por_id.get(mid, ""))
    vazios = [d for d in range(1, 1026) if not learn_ordenado[d]]
    if vazios:
        raise SystemExit("Especies sem nenhum golpe: %s" % vazios[:10])
    max_mid = max(mid for lst in learn_ordenado.values() for mid in lst)
    total_moves = sum(len(v) for v in learn_ordenado.values())
    print("  learnsets: %d especies, %d golpes no total, maior id %d" %
          (1025, total_moves, max_mid))
    print("  grupos usados: %s" %
          ({vg_nome[g]: sum(1 for d in range(1, 1026) if grupo_usado[d] == g)
            for g in sorted(set(x for x in grupo_usado.values() if x is not None))}))

    # --- guias.c: evolucao + sugestao (set singles) ---
    txt_guias = open(args.guias, encoding="utf-8").read()
    pat_guia = re.compile(
        r"\{(\d+),\"([^\"]*)\","
        r"\{\"([^\"]*)\",\"[^\"]*\",\"([^\"]*)\",\{[^}]*\},(\d)\},")
    guias = {}
    for m in pat_guia.finditer(txt_guias):
        dex = int(m.group(1))
        guias[dex] = {
            "evol": m.group(2),
            "item": m.group(3),
            "nature": m.group(4),
            "sugestao": int(m.group(5)),
        }
    faltam_g = [d for d in range(1, 1026) if d not in guias]
    if faltam_g:
        raise SystemExit("Sem guia para dex: %s" % faltam_g[:10])
    print("  guias: %d entradas, %d marcadas como sugestao (gerado)" %
          (len(guias), sum(1 for g in guias.values() if g["sugestao"])))

    # --- emite dados_extra.h ---
    os.makedirs(args.out_dir, exist_ok=True)
    h_path = os.path.join(args.out_dir, "dados_extra.h")
    c_path = os.path.join(args.out_dir, "dados_extra.c")
    with open(h_path, "w", encoding="utf-8") as fh:
        fh.write("""/* Pokemon Comparator - Dados extras (gerado por tools/gerar_dados.py)
 * por DarknessMetal7. NAO EDITE A MAO: rode o gerador de novo.
 * Fontes: PokeAPI data repo (altura/peso e learnsets), guias.c do
 * projeto Pokedex 3DS edition (evolucoes e sugestao de nature/item).
 * ASCII: sem acentos em nenhuma string. */
#pragma once

#include <3ds.h>

/* Altura em decimetros e peso em hectogramas, indice = n. da Dex
 * (1..1025; indice 0 nao usado). Forma padrao de cada especie. */
extern const u16 ALTURA_DM[1026];
extern const u16 PESO_HG[1026];

/* Learnset completo ("todos os golpes"): LEARN_MOVES e um vetor plano
 * de ids de golpes; os golpes da especie `dex` vao de
 * LEARN_OFFSET[dex] ate LEARN_OFFSET[dex+1] (exclusive). Ordem
 * alfabetica pelo nome do golpe. */
extern const u32 LEARN_OFFSET[1027];
extern const u16 LEARN_MOVES[];
extern const u32 LEARN_TOTAL;

/* Nome de exibicao do golpe por id (indice = move_id; NULL quando o
 * id nao e usado por nenhum learnset). Maior id usado: NOME_GOLPE_MAX. */
extern const char *const NOME_GOLPE[];
extern const u16 NOME_GOLPE_MAX;

/* Evolucao (pt-BR) + sugestao de nature/item do set singles do
 * projeto Pokedex 3DS edition. sugestao = 1 quando o set foi gerado
 * (ler como SUGESTAO, nao como set consagrado). Formas usam os dados
 * da especie base. */
typedef struct {
    const char *evol;
    const char *item;
    const char *nature;
    u8 sugestao;
} GuiaResumo;
extern const GuiaResumo GUIA_RESUMO[1026];

/* Descricao da habilidade em pt-BR (source/habilidades_desc.h).
 * Retorna "" quando a habilidade nao esta na tabela. */
const char *hab_descricao(const char *nome);
""")

    def cstr(s):
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

    with open(c_path, "w", encoding="utf-8") as fh:
        fh.write("""/* Pokemon Comparator - Dados extras (gerado por tools/gerar_dados.py)
 * por DarknessMetal7. NAO EDITE A MAO: rode o gerador de novo.
 * Fontes: PokeAPI data repo (altura/peso e learnsets), guias.c do
 * projeto Pokedex 3DS edition (evolucoes e sugestao de nature/item).
 * ASCII: sem acentos em nenhuma string. */
#include "dados_extra.h"
#include "habilidades_desc.h"
#include <string.h>

const u16 ALTURA_DM[1026] = {
""")
        for dex in range(0, 1026):
            fh.write("    %d,%s" % (altura[dex], "\n" if dex % 12 == 11 else " "))
        fh.write("};\n\nconst u16 PESO_HG[1026] = {\n")
        for dex in range(0, 1026):
            fh.write("    %d,%s" % (peso[dex], "\n" if dex % 12 == 11 else " "))
        fh.write("};\n\n")
        # Learnsets
        fh.write("const u32 LEARN_OFFSET[1027] = {\n")
        off = 0
        offsets = []
        for dex in range(0, 1027):
            offsets.append(off)
            if 1 <= dex <= 1025:
                off += len(learn_ordenado[dex])
        for i, o in enumerate(offsets):
            fh.write("    %d,%s" % (o, "\n" if i % 12 == 11 else " "))
        fh.write("};\n\nconst u32 LEARN_TOTAL = %d;\n\n" % total_moves)
        fh.write("const u16 LEARN_MOVES[] = {\n")
        n = 0
        for dex in range(1, 1026):
            for mid in learn_ordenado[dex]:
                fh.write("    %d,%s" % (mid, "\n" if n % 12 == 11 else " "))
                n += 1
        fh.write("};\n\n")
        # Nomes dos golpes
        fh.write("const u16 NOME_GOLPE_MAX = %d;\n\n" % max_mid)
        fh.write("const char *const NOME_GOLPE[] = {\n")
        usados = set()
        for lst in learn_ordenado.values():
            usados.update(lst)
        for mid in range(0, max_mid + 1):
            if mid in usados:
                fh.write("    %s,%s" % (cstr(nome_por_id[mid]), "\n" if mid % 4 == 3 else " "))
            else:
                fh.write("    0,%s" % ("\n" if mid % 4 == 3 else " "))
        fh.write("};\n\n")
        # Guias
        fh.write("const GuiaResumo GUIA_RESUMO[1026] = {\n")
        fh.write('    {"", "", "", 0},\n')
        for dex in range(1, 1026):
            g = guias[dex]
            fh.write("    {%s, %s, %s, %d},\n" % (
                cstr(g["evol"]), cstr(g["item"]), cstr(g["nature"]), g["sugestao"]))
        fh.write("};\n\n")
        fh.write("""const char *hab_descricao(const char *nome) {
    size_t i;
    if (nome == NULL || nome[0] == '\\0') return "";
    for (i = 0; i < sizeof(HAB_DESCS) / sizeof(HAB_DESCS[0]); i++) {
        if (strcmp(HAB_DESCS[i].nome, nome) == 0) return HAB_DESCS[i].desc;
    }
    return "";
}
""")

    report = {
        "especies": 1025,
        "altura_peso_ok": 1025,
        "learnset_total_golpes": total_moves,
        "learnset_min": min(len(v) for v in learn_ordenado.values()),
        "learnset_max": max(len(v) for v in learn_ordenado.values()),
        "learnset_media": round(total_moves / 1025, 1),
        "nome_golpe_max_id": max_mid,
        "grupos_versao_usados": {vg_nome[g]: sum(1 for d in range(1, 1026) if grupo_usado[d] == g)
                                  for g in sorted(set(x for x in grupo_usado.values() if x is not None))},
        "guias": len(guias),
        "guias_sugestao_gerado": sum(1 for g in guias.values() if g["sugestao"]),
        "golpes_principais_unidos": n_main,
    }
    with open(args.report, "w", encoding="utf-8") as fh:
        json.dump(report, fh, indent=2, ensure_ascii=False)
    print(json.dumps(report, indent=2, ensure_ascii=False))
    print("OK: %s e %s" % (h_path, c_path))


if __name__ == "__main__":
    main()
