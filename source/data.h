/* Pokémon Comparator — Dados e tipos
 * Homebrew standalone para Nintendo 3DS por DarknessMetal7.
 *
 * Tipos, tabela de efetividade (Gen 6+, com o tipo Fada e o nerf do
 * Aço), estrutura de cada Pokémon e as regras de vitrine.
 *
 * REGRA DE VITRINE: espécies da Gen 8 e da Gen 9 (e formas dessas
 * gerações) NÃO existem nos jogos de 3DS — elas aparecem na lista e
 * na comparação SÓ PARA VER ("só vitrine"), marcadas como tal.
 * Este app NÃO edita saves e NÃO injeta nada: ele só compara.
 * A mesma regra vale para itens, natures, formas e habilidades
 * mostradas nas informações: o que é de jogo posterior e não existe
 * nos jogos de 3DS fica só de vitrine.
 *
 * NOMES: os nomes de espécies, habilidades e golpes são os oficiais
 * em inglês, como nos jogos de 3DS (que não têm pt-BR). Toda a
 * interface, os tipos e as descrições são em pt-BR. */

#pragma once

#include <3ds.h>

/* --- Tipos (ordem da tabela de efetividade) --- */
#define T_NORMAL   0
#define T_LUTADOR  1
#define T_VOADOR   2
#define T_VENENO   3
#define T_TERRA    4
#define T_PEDRA    5
#define T_INSETO   6
#define T_FANTASMA 7
#define T_ACO      8
#define T_FOGO     9
#define T_AGUA     10
#define T_GRAMA    11
#define T_ELETRICO 12
#define T_PSIQUICO 13
#define T_GELO     14
#define T_DRAGAO   15
#define T_SOMBRIO  16
#define T_FADA     17
#define T_NENHUM   18
#define NUM_TIPOS  18

/* Nomes dos tipos em pt-BR (para a tela). */
extern const char *const TIPO_NOMES[NUM_TIPOS + 1];

/* Tabela de efetividade: [ataque][defesa] = 0 (sem efeito), 2 (0.5x),
 * 4 (1x) ou 8 (2x) - valores em QUARTOS, para o 0.25x sair exato
 * (ver tipo_mult). Gen 6+ (Fada existe; Aço não resiste mais a
 * Sombrio nem a Fantasma). */
extern const u8 TIPO_EFETIVIDADE[NUM_TIPOS][NUM_TIPOS];

/* Multiplicador do golpe do tipo `atk` contra um Pokémon dos tipos
 * `def1`/`def2` (def2 pode ser T_NENHUM). Retorna em quartos:
 * 0, 1 (0.25x), 2 (0.5x), 4 (1x), 8 (2x) ou 16 (4x). */
u8 tipo_mult(u8 atk, u8 def1, u8 def2);

/* --- Um Pokémon da tabela --- */
typedef struct {
    u16 dex;              /* nº da Pokédex Nacional (1-1025) */
    const char *nome;     /* nome oficial (inglês, como nos jogos) */
    u8 tipo1, tipo2;      /* T_NENHUM se só tiver um tipo */
    const char *hab1;     /* habilidade 1 ("" se não tem) */
    const char *hab2;     /* habilidade 2 ("" se não tem) */
    const char *habH;     /* habilidade oculta ("" se não tem) */
    u8 hp, atk, def, spa, spd, spe; /* stats base */
    const char *golpes[4]; /* golpes principais ("" = vazio) */
} PokeInfo;

/* Formas regionais/alternativas (ex.: Meowth de Galar). `dex` é o nº
 * da espécie base; `gen` é a geração da forma (7 = Alola,
 * 8 = Galar/Hisui, 9 = Paldea). */
typedef struct {
    u16 dex;
    const char *nome;
    u8 tipo1, tipo2;
    const char *hab1;
    const char *hab2;
    const char *habH;
    u8 hp, atk, def, spa, spd, spe;
    const char *golpes[4];
    u8 gen;
} PokeForma;

/* --- Tabelas (source/pokedex.c) --- */
extern const PokeInfo POKEDEX[];
extern const u16 POKEDEX_COUNT; /* 1025 espécies */
extern const PokeForma POKE_FORMAS[];
extern const u16 POKE_FORMAS_COUNT;

/* Geração de estreia de uma espécie pelo nº da Dex. */
static inline u8 dex_para_gen(u16 dex) {
    if (dex <= 151) return 1;
    if (dex <= 251) return 2;
    if (dex <= 386) return 3;
    if (dex <= 493) return 4;
    if (dex <= 649) return 5;
    if (dex <= 721) return 6;
    if (dex <= 809) return 7;
    if (dex <= 905) return 8; /* 899-905: evolucoes de Hisui (Legends: Arceus, Gen 8) */
    return 9;
}

/* 1 = só vitrine (Gen 8/9: não existe nos jogos de 3DS);
 * 0 = normal (Gen 1-7: existe nos jogos de 3DS). */
static inline int poke_eh_vitrine(u16 dex) {
    return dex_para_gen(dex) >= 8;
}

static inline int forma_eh_vitrine(const PokeForma *f) {
    return f->gen >= 8;
}

/* Total dos stats base. */
static inline u16 poke_total(const PokeInfo *p) {
    return (u16)(p->hp + p->atk + p->def + p->spa + p->spd + p->spe);
}

static inline u16 forma_total(const PokeForma *f) {
    return (u16)(f->hp + f->atk + f->def + f->spa + f->spd + f->spe);
}

/* Busca por nº da Dex (1-1025). Retorna NULL se fora do alcance. */
const PokeInfo *pokedex_por_numero(u16 dex);

/* Busca por nome exato (case-insensitive). Retorna NULL se não achar. */
const PokeInfo *pokedex_por_nome(const char *nome);
