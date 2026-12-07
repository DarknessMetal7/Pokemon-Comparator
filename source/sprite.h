/* Pokémon Comparator — Sprites do cartão SD (sob demanda)
 * por DarknessMetal7.
 *
 * Um sprite carregado do SD (ou vazio = placeholder). */

#pragma once

#include <3ds.h>
#include <citro2d.h>

typedef struct {
    C2D_Image img; /* img.tex / img.subtex são NULL quando vazio */
    int ok;
} Sprite;

/* Carrega sdmc:/3ds/PokemonComparator/sprites/%04d.png (dex).
 * Retorna 1 e preenche sp (sp->ok = 1) se carregou; retorna 0 se o
 * arquivo não existe, não é PNG válido ou é grande demais — nesse
 * caso o app desenha um placeholder e continua normalmente. */
int sprite_carregar(u16 dex, Sprite *sp);

/* Libera a textura (chamar antes de recarregar ou ao sair). */
void sprite_liberar(Sprite *sp);
