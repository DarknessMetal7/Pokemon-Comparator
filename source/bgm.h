/* Musica de fundo (BGM) do Pokemon Comparator — NDSP em loop.
 * Toca romfs:/bgm.wav (PCM16 mono 22050 Hz) na tela principal e
 * continua em loop durante todo o app. Qualquer falha (sem DSP,
 * arquivo ausente/formato errado) = silencio, o app segue normal. */
#pragma once

void bgm_init(void); /* chamar depois de romfsInit() */
void bgm_exit(void); /* chamar antes de romfsExit() */
