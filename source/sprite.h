/* Pokémon Comparator — Sprites EMBUTIDOS no romfs (sob demanda)
 * por DarknessMetal7.
 *
 * Um sprite carregado do romfs embutido (ou do SD, como sobrescrita
 * opcional) — ou vazio = placeholder. */

#pragma once

#include <3ds.h>
#include <citro2d.h>

typedef struct {
    C2D_Image img; /* img.tex / img.subtex são NULL quando vazio */
    int ok;
} Sprite;

/* Carrega o sprite do Pokémon (dex), nesta ordem: (1) o cartão SD,
 * sdmc:/3ds/PokemonComparator/sprites/%04d.png — sobrescrita
 * OPCIONAL, para sprites personalizados; (2) o romfs embutido,
 * romfs:/sprites/%04d.png — padrão, sem configuração.
 * Retorna 1 e preenche sp (sp->ok = 1) se carregou; retorna 0 se o
 * arquivo não existe em nenhum dos dois lugares, não é PNG válido
 * ou é grande demais — nesse caso o app desenha um placeholder e
 * continua normalmente. */
int sprite_carregar(u16 dex, Sprite *sp);

/* Libera a textura (chamar antes de recarregar ou ao sair). */
void sprite_liberar(Sprite *sp);
