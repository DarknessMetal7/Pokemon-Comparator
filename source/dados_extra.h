/* Pokemon Comparator - Dados extras (gerado por tools/gerar_dados.py)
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
