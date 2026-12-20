/* Pokemon Comparator — Sprites EMBUTIDOS no romfs (sob demanda)
 * por DarknessMetal7.
 *
 * Um sprite carregado (do SD, como sobrescrita opcional, ou do
 * romfs embutido — ou vazio = emblema do tipo). O lodepng decodifica
 * o PNG para RGBA8 e os pixels sao reescritos em blocos 8x8
 * (ordem de Morton), como a GPU do 3DS espera, com a conversao de
 * canais R,G,B,A -> A,B,G,R (ver o comentario em source/sprite.c).
 *
 * Dois tamanhos de uso (reconstrucao Opcao A, estilo PKSM):
 *  - grade 6x5 da tela de baixo: sprite PRE-REDUZIDO para no maximo
 *    48x48 (media de area) -> textura 64x64 RGBA8 = 16 KB; as 30 da
 *    pagina = ~480 KB de memoria linear. Seguro no Old 3DS.
 *  - sprites grandes do cursor e dos 2 lados: PNG inteiro
 *    (96x96) -> textura 128x128 = 64 KB cada, no maximo 3.
 * Total vivo ao mesmo tempo: ~672 KB. A reducao e feita uma vez por pagina da
 * grade (cache em main.c), nunca a cada movimento do cursor. */

#pragma once

#include <3ds.h>
#include <citro2d.h>

typedef struct {
    C2D_Image img; /* img.tex / img.subtex sao NULL quando vazio */
    int ok;
} Sprite;

/* Carrega o sprite de `dex` no tamanho original do PNG (96x96),
 * nesta ordem: (1) a sobrescrita opcional no SD,
 * Pre-condicao: *sp vazio ou ja liberado com sprite_liberar().
 * sdmc:/3ds/PokemonComparator/sprites/%04d.png, se o arquivo existir;
 * (2) o sprite embutido, romfs:/sprites/%04d.png.
 * Retorna 1 e preenche sp (sp->ok = 1) se carregou; retorna 0 se o
 * arquivo nao existe em nenhum dos dois lugares, nao e PNG valido
 * ou e grande demais — nesse caso o app desenha o emblema do tipo
 * e continua normalmente. */
int sprite_carregar(u16 dex, Sprite *sp);

/* Sprite da FORMA (indice global em POKE_FORMAS, 0..296 — mesma
 * ordem da Pokedex 3DS edition): romfs:/sprites/formas/%03d.png
 * (96x96, mesmo padrao/bswap32), com sobrescrita opcional no SD em
 * sdmc:/3ds/PokemonComparator/sprites/formas/%03d.png.
 * 289 das 297 formas tem sprite embutido; retorna 0 nas 8 sem
 * sprite na fonte (284-291, montarias Koraidon/Miraidon) — quem
 * chama cai para o sprite da especie base e avisa nos detalhes. */
int sprite_carregar_forma(int formaGlobal, Sprite *sp);

/* Igual a sprite_carregar(), mas pre-reduz a imagem para caber em
 * maxDim x maxDim (media de area com peso do alfa) antes de subir
 * para a GPU. E o caminho da grade 6x5 (maxDim = 48): a celula
 * desenha ~40px, entao guardar 96x96 por celula so gastaria
 * memoria linear (30 x 64 KB = ~1,9 MB) sem ganho visual. Com a
 * pre-reducao a textura cai para 64x64 (16 KB) e a minificacao
 * final 48 -> 40px fica suave com GPU_LINEAR. */
int sprite_carregar_reduzido(u16 dex, Sprite *sp, int maxDim);

/* Igual a sprite_carregar_forma(), mas pre-reduzido (grade 6x5
 * da lista de formas, maxDim = 48). */
int sprite_carregar_forma_reduzido(int formaGlobal, Sprite *sp, int maxDim);

/* Libera a textura (chamar antes de recarregar ou ao sair). */
void sprite_liberar(Sprite *sp);
