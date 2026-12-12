/* Pokémon Comparator para Nintendo 3DS
 * por DarknessMetal7.
 *
 * Escolha DOIS Pokémon na tela de baixo e compare lado a lado na tela
 * de cima: sprite, nome, numero na Pokedex, tipos, habilidades, stats
 * base + total, golpes principais e quem leva vantagem de tipo.
 *
 * O app NÃO edita saves, só compara. Espécies de jogos posteriores
 * aos de 3DS (Gen 8 e 9) entram como VITRINE: aparecem para ver,
 * marcadas como "só vitrine", sem nenhuma função de injeção/clone.
 *
 * Controles:
 *   D-pad Cima/Baixo - navegar na lista (1 por 1)
 *   D-pad Esq/Dir    - pular 10
 *   L                - voltar 100
 *   A                - escolher para o lado 1, depois lado 2
 *                      (A de novo troca o lado 2)
 *   A num Pokemon ja escolhido - abre a pagina de DETALHES dele
 *                      (info, habilidades, golpes; B volta)
 *   X                - limpar a seleção (os dois lados)
 *   Y                - busca por letra (Cima/Baixo muda a letra,
 *                      A aplica, B cancela, X limpa o filtro)
 *   B                - voltar (cancela a busca por letra, ou limpa
 *                      o último lado escolhido; nos detalhes, sai)
 *   R                - alternar a lista entre Espécies (1025) e
 *                      Formas (Alola/Galar/Hisui/Paldea, 58)
 *   SELECT           - trocar os lados
 *   START            - minimizar para o HOME Menu (sem fechar)
 *
 * Pagina de DETALHES (A num Pokemon ja escolhido):
 *   L/R              - trocar entre Info / Habilidades / Golpes
 *   D-pad Cima/Baixo - passar as paginas de golpes (16 por pagina)
 *   B                - voltar a comparacao
 *   A tela de Info traz altura, peso, total de stats, tipos,
 *   evolucao, sugestao de nature/item e fraquezas/resistencias.
 *   A de Habilidades traz cada habilidade COM a descricao em pt-BR
 *   (a oculta esta marcada). A de Golpes traz TODOS os golpes que a
 *   especie aprende (learnset do grupo de versao mais recente).
 *
 * Sprites: EMBUTIDOS no romfs sob demanda (só o Pokémon
 * exibido/selecionado, no máximo 2 texturas vivas) — ver sprite.c.
 * O SD só serve como sobrescrita opcional. Sem sprite em nenhum
 * lugar, o app desenha um placeholder e continua com todas as
 * informações em texto.
 *
 * Textos na tela são ASCII de propósito (o app não depende de fonte
 * com acentos). "Pokemon Comparator" = "Pokémon Comparator". */

#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wimplicit-function-declaration"
#pragma GCC diagnostic ignored "-Wimplicit-int"
#pragma GCC diagnostic ignored "-Wint-conversion"
#pragma GCC diagnostic ignored "-Wreturn-type"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wdiscarded-qualifiers"
#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"
#pragma GCC diagnostic ignored "-Wpointer-sign"
#pragma GCC diagnostic ignored "-Wswitch"
#pragma GCC diagnostic ignored "-Wparentheses"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wunused-function"

#include <3ds.h>
#include <citro2d.h>
#include "sprites_t3x.h"
#include "data.h"
#include "dados_extra.h"
#include "sprite.h"
#include "bgm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COL_BLUE   C2D_Color32(0x66, 0xAA, 0xFF, 0xFF)
#define COL_YELLOW C2D_Color32(0xFF, 0xD9, 0x4D, 0xFF)
#define COL_GREEN  C2D_Color32(0x33, 0xDD, 0x66, 0xFF)
#define COL_RED    C2D_Color32(0xFF, 0x55, 0x55, 0xFF)
#define COL_WHITE  C2D_Color32(0xFF, 0xFF, 0xFF, 0xFF)
#define COL_GRAY   C2D_Color32(0xB0, 0xB8, 0xC8, 0xFF)
#define COL_DIMGRAY C2D_Color32(0x77, 0x88, 0x99, 0xFF)
#define COL_PANEL  C2D_Color32(0x00, 0x00, 0x00, 0x8C)
#define COL_BARBG  C2D_Color32(0x30, 0x38, 0x48, 0xFF)
#define COL_BARLOSE C2D_Color32(0x8A, 0x94, 0xA6, 0xFF)
#define COL_CYAN   C2D_Color32(0x4D, 0xD9, 0xFF, 0xFF)

/* ---------- layout ---------- */
#define TOP_PANEL_Y 42
#define TOP_STEP 13
#define TOP_X1 8
#define TOP_X2 204
#define SPRITE_PX 40
#define BOT_STEP 15
#define BOT_LIST_ROWS 10
#define DET_MOVE_COLS 2
#define DET_MOVE_ROWS 8
#define DET_MOVE_PER_PAGE (DET_MOVE_COLS * DET_MOVE_ROWS)

/* ---------- dados de exibição (espécie ou forma, unificado) ---------- */
typedef struct {
    u16 dex;
    char nome[32];
    u8 tipo1, tipo2;
    char hab1[24], hab2[24], habH[24];
    u8 hp, atk, def, spa, spd, spe;
    char golpes[4][24];
    u8 gen;
    int vitrine;
    u16 altura_dm; /* decimetros (0.7 m = 7); 0 = sem dado */
    u16 peso_hg;   /* hectogramas (6.9 kg = 69) */
} DispPoke;

static void disp_de_especie(int idx, DispPoke *d) {
    const PokeInfo *p = &POKEDEX[idx];
    memset(d, 0, sizeof(*d));
    d->dex = p->dex;
    snprintf(d->nome, sizeof(d->nome), "%s", p->nome);
    d->tipo1 = p->tipo1; d->tipo2 = p->tipo2;
    snprintf(d->hab1, sizeof(d->hab1), "%s", p->hab1);
    snprintf(d->hab2, sizeof(d->hab2), "%s", p->hab2);
    snprintf(d->habH, sizeof(d->habH), "%s", p->habH);
    d->hp = p->hp; d->atk = p->atk; d->def = p->def;
    d->spa = p->spa; d->spd = p->spd; d->spe = p->spe;
    snprintf(d->golpes[0], sizeof(d->golpes[0]), "%s", p->golpes[0]);
    snprintf(d->golpes[1], sizeof(d->golpes[1]), "%s", p->golpes[1]);
    snprintf(d->golpes[2], sizeof(d->golpes[2]), "%s", p->golpes[2]);
    snprintf(d->golpes[3], sizeof(d->golpes[3]), "%s", p->golpes[3]);
    d->gen = dex_para_gen(p->dex);
    d->vitrine = poke_eh_vitrine(p->dex);
    d->altura_dm = ALTURA_DM[p->dex];
    d->peso_hg = PESO_HG[p->dex];
}

static void disp_de_forma(int idx, DispPoke *d) {
    const PokeForma *f = &POKE_FORMAS[idx];
    memset(d, 0, sizeof(*d));
    d->dex = f->dex;
    snprintf(d->nome, sizeof(d->nome), "%s", f->nome);
    d->tipo1 = f->tipo1; d->tipo2 = f->tipo2;
    snprintf(d->hab1, sizeof(d->hab1), "%s", f->hab1);
    snprintf(d->hab2, sizeof(d->hab2), "%s", f->hab2);
    snprintf(d->habH, sizeof(d->habH), "%s", f->habH);
    d->hp = f->hp; d->atk = f->atk; d->def = f->def;
    d->spa = f->spa; d->spd = f->spd; d->spe = f->spe;
    snprintf(d->golpes[0], sizeof(d->golpes[0]), "%s", f->golpes[0]);
    snprintf(d->golpes[1], sizeof(d->golpes[1]), "%s", f->golpes[1]);
    snprintf(d->golpes[2], sizeof(d->golpes[2]), "%s", f->golpes[2]);
    snprintf(d->golpes[3], sizeof(d->golpes[3]), "%s", f->golpes[3]);
    d->gen = f->gen;
    d->vitrine = forma_eh_vitrine(f);
    /* Formas usam altura/peso da especie base (aproximacao; ver README). */
    d->altura_dm = ALTURA_DM[f->dex];
    d->peso_hg = PESO_HG[f->dex];
}

/* Multiplicador em quartos -> texto ("2x", "0.5x", "0.25x", "1x"...). */
static const char *mult_texto(u8 q) {
    switch (q) {
        case 0: return "0x";
        case 1: return "0.25x";
        case 2: return "0.5x";
        case 4: return "1x";
        case 8: return "2x";
        case 16: return "4x";
        default: return "?x";
    }
}

/* Melhor STAB de "at" contra "df": tipo e multiplicador (em quartos). */
static void melhor_stab(const DispPoke *at, const DispPoke *df, u8 *tipo, u8 *mult) {
    u8 m1 = tipo_mult(at->tipo1, df->tipo1, df->tipo2);
    u8 m2 = 0;
    *tipo = at->tipo1; *mult = m1;
    if (at->tipo2 != T_NENHUM) {
        m2 = tipo_mult(at->tipo2, df->tipo1, df->tipo2);
        if (m2 > m1) { *tipo = at->tipo2; *mult = m2; }
    }
}

/* ---------- estado ---------- */
static int listMode = 0; /* 0 = espécies, 1 = formas */
static int viewIdx[1025];
static int viewCount = 0;
static int cursor = 0;
static int scroll = 0;
static char filterLetter = 0; /* 0 = sem filtro, senão 'A'..'Z' */
static int picker = 0;
static char pickLetter = 'A';

typedef struct { int set; int isForma; int idx; } Lado;
static Lado lado[2];
static Sprite sprLado[2];
static DispPoke dispLado[2]; /* último DispPoke resolvido de cada lado */

/* Página de detalhes: -1 = desligada, 0/1 = lado em detalhes.
 * detalhePag: 0 = Info, 1 = Habilidades, 2 = Golpes. */
static int detalhe = -1;
static int detalhePag = 0;
static int detalheMovePage = 0;

static char msg[128] = "";
static u32 msgColor;
static int needRedraw = 1;

/* ---------- interface ---------- */
static C3D_RenderTarget *topTarget = NULL;
static C3D_RenderTarget *botTarget = NULL;
static C2D_SpriteSheet sheet;
static C2D_Image imgTop, imgBot;
static int bgOk = 0;
static C2D_TextBuf textBuf = NULL;

#define UI_MAX_LINES 96
#define UI_MAX_LEN 64
typedef struct {
    char text[UI_MAX_LEN];
    u32 color;
} UiLine;
static UiLine botLines[UI_MAX_LINES];
static int botLineCount = 0;

static void truncLine(char *dst, const char *src, int maxLen) {
    if (dst == NULL || src == NULL) return;
    snprintf(dst, UI_MAX_LEN, "%s", src);
    if ((int)strlen(dst) > maxLen) {
        dst[maxLen] = '\0';
        if (maxLen >= 3) {
            dst[maxLen - 1] = '.';
            dst[maxLen - 2] = '.';
            dst[maxLen - 3] = '.';
        }
    }
}

static void addLine(UiLine *lines, int *count, const char *text, u32 color) {
    if (lines == NULL || count == NULL || text == NULL) return;
    if (*count >= UI_MAX_LINES) return;
    truncLine(lines[*count].text, text, UI_MAX_LEN - 1);
    lines[*count].color = color;
    (*count)++;
}

static void drawTextLine(float x, float y, const char *text, u32 color) {
    C2D_Text t;
    if (textBuf == NULL || text == NULL || text[0] == '\0') return;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, text);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, 0.5f, 0.5f, color);
}

/* ---------- lista ---------- */
static const char *nome_da_entrada(int modo, int idx) {
    if (modo == 0) return POKEDEX[idx].nome;
    return POKE_FORMAS[idx].nome;
}

static int vitrine_da_entrada(int modo, int idx) {
    if (modo == 0) return poke_eh_vitrine(POKEDEX[idx].dex);
    return forma_eh_vitrine(&POKE_FORMAS[idx]);
}

static u16 dex_da_entrada(int modo, int idx) {
    if (modo == 0) return POKEDEX[idx].dex;
    return POKE_FORMAS[idx].dex;
}

static void rebuildView(void) {
    int total = (listMode == 0) ? POKEDEX_COUNT : POKE_FORMAS_COUNT;
    int i;
    viewCount = 0;
    for (i = 0; i < total; i++) {
        const char *nm = nome_da_entrada(listMode, i);
        if (filterLetter) {
            char c = nm[0];
            if (c >= 'a' && c <= 'z') c -= 32;
            if (c != filterLetter) continue;
        }
        viewIdx[viewCount++] = i;
    }
    if (cursor >= viewCount) cursor = (viewCount > 0) ? viewCount - 1 : 0;
    if (cursor < 0) cursor = 0;
    if (scroll > cursor) scroll = cursor;
    if (scroll < 0) scroll = 0;
}

static void ajustar_scroll(void) {
    if (cursor < scroll) scroll = cursor;
    if (cursor >= scroll + BOT_LIST_ROWS) scroll = cursor - BOT_LIST_ROWS + 1;
    if (scroll < 0) scroll = 0;
}

static void carregar_sprite_lado(int n) {
    u16 dex;
    sprite_liberar(&sprLado[n]);
    if (!lado[n].set) return;
    dex = dex_da_entrada(lado[n].isForma, lado[n].idx);
    sprite_carregar(dex, &sprLado[n]);
}

static void resolver_lado(int n) {
    if (!lado[n].set) {
        memset(&dispLado[n], 0, sizeof(DispPoke));
        return;
    }
    if (lado[n].isForma) disp_de_forma(lado[n].idx, &dispLado[n]);
    else disp_de_especie(lado[n].idx, &dispLado[n]);
}

static void selecionar_atual(void) {
    int idx;
    if (viewCount == 0) {
        snprintf(msg, sizeof(msg), "Nada com essa letra. X limpa o filtro.");
        msgColor = COL_RED;
        return;
    }
    idx = viewIdx[cursor];
    /* A num Pokemon ja escolhido abre a pagina de DETALHES dele
     * (em vez de selecionar de novo). */
    if (lado[0].set && lado[0].isForma == listMode && lado[0].idx == idx) {
        detalhe = 0; detalhePag = 0; detalheMovePage = 0;
        snprintf(msg, sizeof(msg), "Detalhes: %s (B volta)", dispLado[0].nome);
        msgColor = COL_YELLOW;
        return;
    }
    if (lado[1].set && lado[1].isForma == listMode && lado[1].idx == idx) {
        detalhe = 1; detalhePag = 0; detalheMovePage = 0;
        snprintf(msg, sizeof(msg), "Detalhes: %s (B volta)", dispLado[1].nome);
        msgColor = COL_YELLOW;
        return;
    }
    if (!lado[0].set) {
        lado[0].set = 1; lado[0].isForma = listMode; lado[0].idx = idx;
        resolver_lado(0);
        carregar_sprite_lado(0);
        snprintf(msg, sizeof(msg), "Lado 1 = %s", dispLado[0].nome);
        msgColor = COL_GREEN;
    } else {
        lado[1].set = 1; lado[1].isForma = listMode; lado[1].idx = idx;
        resolver_lado(1);
        carregar_sprite_lado(1);
        snprintf(msg, sizeof(msg), "Lado 2 = %s", dispLado[1].nome);
        msgColor = COL_GREEN;
    }
}

static void limpar_lados(void) {
    int i;
    detalhe = -1;
    for (i = 0; i < 2; i++) {
        sprite_liberar(&sprLado[i]);
        lado[i].set = 0;
        memset(&dispLado[i], 0, sizeof(DispPoke));
    }
    snprintf(msg, sizeof(msg), "Selecao limpa.");
    msgColor = COL_GREEN;
}

static void trocar_lados(void) {
    Lado tmpL;
    Sprite tmpS;
    DispPoke tmpD;
    if (!lado[0].set && !lado[1].set) {
        snprintf(msg, sizeof(msg), "Nada pra trocar. Escolha 2 Pokemon.");
        msgColor = COL_RED;
        return;
    }
    tmpL = lado[0]; lado[0] = lado[1]; lado[1] = tmpL;
    tmpS = sprLado[0]; sprLado[0] = sprLado[1]; sprLado[1] = tmpS;
    tmpD = dispLado[0]; dispLado[0] = dispLado[1]; dispLado[1] = tmpD;
    snprintf(msg, sizeof(msg), "Lados trocados.");
    msgColor = COL_GREEN;
}

/* ---------- montagem das telas ---------- */
static void drawTopColumns(void) {
    /* Desenha as 14 linhas da comparação, duas colunas. Cada linha tem
     * base y = TOP_PANEL_Y + 11 + linha * TOP_STEP. */
    char buf[UI_MAX_LEN];
    char buf2[UI_MAX_LEN];
    char hab[48];
    const char *rot[6] = { "HP", "ATQ", "DEF", "SPA", "SPD", "VEL" };
    u8 statsL[6], statsR[6];
    int totalL = 0, totalR = 0;
    int i, s;
    float base;
    u32 cor;

    statsL[0] = dispLado[0].hp; statsL[1] = dispLado[0].atk; statsL[2] = dispLado[0].def;
    statsL[3] = dispLado[0].spa; statsL[4] = dispLado[0].spd; statsL[5] = dispLado[0].spe;
    statsR[0] = dispLado[1].hp; statsR[1] = dispLado[1].atk; statsR[2] = dispLado[1].def;
    statsR[3] = dispLado[1].spa; statsR[4] = dispLado[1].spd; statsR[5] = dispLado[1].spe;
    for (i = 0; i < 6; i++) { totalL += statsL[i]; totalR += statsR[i]; }

    /* Linha 0: nomes (+ tag VITRINE em vermelho, desenhada à parte). */
    base = (float)(TOP_PANEL_Y + 11);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) snprintf(buf, sizeof(buf), "%s", dispLado[s].nome);
        else snprintf(buf, sizeof(buf), "---");
        drawTextLine(x, base, buf, COL_WHITE);
        if (lado[s].set && dispLado[s].vitrine) {
            drawTextLine(x + (float)strlen(buf) * 6.0f + 6.0f, base, "[VITRINE]", COL_RED);
        }
    }

    /* Linha 1: numero na Pokedex e geração. */
    base = (float)(TOP_PANEL_Y + 11 + 1 * TOP_STEP);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) snprintf(buf, sizeof(buf), "#%04d - Gen %d", (int)dispLado[s].dex, (int)dispLado[s].gen);
        else snprintf(buf, sizeof(buf), "--");
        drawTextLine(x, base, buf, COL_GRAY);
    }

    /* Linha 2: tipos. */
    base = (float)(TOP_PANEL_Y + 11 + 2 * TOP_STEP);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) {
            if (dispLado[s].tipo2 != T_NENHUM)
                snprintf(buf, sizeof(buf), "Tipos: %s / %s", TIPO_NOMES[dispLado[s].tipo1], TIPO_NOMES[dispLado[s].tipo2]);
            else
                snprintf(buf, sizeof(buf), "Tipos: %s", TIPO_NOMES[dispLado[s].tipo1]);
        } else snprintf(buf, sizeof(buf), "Tipos: --");
        drawTextLine(x, base, buf, COL_WHITE);
    }

    /* Linha 3: habilidades (hab1 + hab2, truncado). */
    base = (float)(TOP_PANEL_Y + 11 + 3 * TOP_STEP);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) {
            if (dispLado[s].hab2[0] != '\0')
                snprintf(hab, sizeof(hab), "%s, %s", dispLado[s].hab1, dispLado[s].hab2);
            else
                snprintf(hab, sizeof(hab), "%s", dispLado[s].hab1);
            snprintf(buf, sizeof(buf), "Hab: %s", hab);
            truncLine(buf2, buf, 30);
            drawTextLine(x, base, buf2, COL_WHITE);
        } else {
            drawTextLine(x, base, "Hab: --", COL_WHITE);
        }
    }

    /* Linha 4: habilidade oculta. */
    base = (float)(TOP_PANEL_Y + 11 + 4 * TOP_STEP);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) {
            if (dispLado[s].habH[0] != '\0') snprintf(buf, sizeof(buf), "Oculta: %s", dispLado[s].habH);
            else snprintf(buf, sizeof(buf), "Oculta: -");
            truncLine(buf2, buf, 30);
            drawTextLine(x, base, buf2, COL_GRAY);
        } else {
            drawTextLine(x, base, "Oculta: --", COL_GRAY);
        }
    }

    /* Linhas 5-10: stats com barras. O numero do vencedor fica verde. */
    for (i = 0; i < 6; i++) {
        base = (float)(TOP_PANEL_Y + 11 + (5 + i) * TOP_STEP);
        for (s = 0; s < 2; s++) {
            float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
            float barX = (s == 0) ? 64.0f : 260.0f;
            u8 v = (s == 0) ? statsL[i] : statsR[i];
            u8 ov = (s == 0) ? statsR[i] : statsL[i];
            u32 corTexto = COL_WHITE;
            if (lado[s].set) snprintf(buf, sizeof(buf), "%s %3d", rot[i], (int)v);
            else snprintf(buf, sizeof(buf), "%s  --", rot[i]);
            if (lado[0].set && lado[1].set) {
                corTexto = (v > ov) ? COL_GREEN : ((v < ov) ? COL_WHITE : COL_YELLOW);
            }
            drawTextLine(x, base, buf, corTexto);
            if (lado[s].set) {
                /* Fundo da barra + preenchimento. */
                C2D_DrawRectSolid(barX, base - 10.0f, 0.2f, 120.0f, 8.0f, COL_BARBG);
                if (lado[0].set && lado[1].set) {
                    cor = (v > ov) ? COL_GREEN : ((v < ov) ? COL_BARLOSE : COL_YELLOW);
                } else {
                    cor = COL_CYAN;
                }
                C2D_DrawRectSolid(barX, base - 10.0f, 0.3f, (float)v * 120.0f / 255.0f, 8.0f, cor);
            }
        }
    }

    /* Linha 11: total. */
    base = (float)(TOP_PANEL_Y + 11 + 11 * TOP_STEP);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) {
            int tot = (s == 0) ? totalL : totalR;
            int outro = (s == 0) ? totalR : totalL;
            snprintf(buf, sizeof(buf), "Total: %d", tot);
            if (lado[0].set && lado[1].set)
                cor = (tot > outro) ? COL_GREEN : ((tot < outro) ? COL_WHITE : COL_YELLOW);
            else
                cor = COL_WHITE;
            drawTextLine(x, base, buf, cor);
        } else {
            drawTextLine(x, base, "Total: --", COL_WHITE);
        }
    }

    /* Linha 12: golpes principais (2 primeiros). */
    base = (float)(TOP_PANEL_Y + 11 + 12 * TOP_STEP);
    for (s = 0; s < 2; s++) {
        float x = (s == 0) ? (float)TOP_X1 : (float)TOP_X2;
        if (lado[s].set) {
            if (dispLado[s].golpes[1][0] != '\0')
                snprintf(buf, sizeof(buf), "Golpes: %s, %s", dispLado[s].golpes[0], dispLado[s].golpes[1]);
            else if (dispLado[s].golpes[0][0] != '\0')
                snprintf(buf, sizeof(buf), "Golpes: %s", dispLado[s].golpes[0]);
            else
                snprintf(buf, sizeof(buf), "Golpes: --");
            truncLine(buf2, buf, 30);
            drawTextLine(x, base, buf2, COL_WHITE);
        } else {
            drawTextLine(x, base, "Golpes: --", COL_WHITE);
        }
    }

    /* Linha 13: vantagem de tipo (melhor STAB de cada lado). */
    base = (float)(TOP_PANEL_Y + 11 + 13 * TOP_STEP);
    if (lado[0].set && lado[1].set) {
        u8 t1, m1, t2, m2;
        melhor_stab(&dispLado[0], &dispLado[1], &t1, &m1);
        melhor_stab(&dispLado[1], &dispLado[0], &t2, &m2);
        snprintf(buf, sizeof(buf), "STAB: Esq %s %s - Dir %s %s",
                 TIPO_NOMES[t1], mult_texto(m1), TIPO_NOMES[t2], mult_texto(m2));
        drawTextLine((float)TOP_X1, base, buf, COL_YELLOW);
    } else {
        drawTextLine((float)TOP_X1, base, "Escolha 2 Pokemon na tela de baixo.", COL_BLUE);
    }
}

/* ---------- pagina de detalhes ---------- */
/* Escreve `texto` quebrado em linhas de no maximo `maxChars` caracteres
 * (quebra em espacos), a partir de (x, y), avancando y por TOP_STEP.
 * Retorna a proxima y livre. */
static float escrever_quebrado(const char *texto, float x, float y, int maxChars, u32 cor) {
    char linha[96];
    int li = 0;
    const char *p;
    if (texto == NULL) return y;
    p = texto;
    while (*p != '\0') {
        const char *w;
        int wl;
        while (*p == ' ') p++;
        if (*p == '\0') break;
        w = p;
        while (*p != '\0' && *p != ' ') p++;
        wl = (int)(p - w);
        if (li > 0 && li + 1 + wl > maxChars) {
            linha[li] = '\0';
            drawTextLine(x, y, linha, cor);
            y += (float)TOP_STEP;
            li = 0;
        }
        if (li > 0) linha[li++] = ' ';
        if (li + wl >= (int)sizeof(linha)) wl = (int)sizeof(linha) - li - 1;
        if (wl > 0) {
            memcpy(linha + li, w, (size_t)wl);
            li += wl;
        }
    }
    if (li > 0) {
        linha[li] = '\0';
        drawTextLine(x, y, linha, cor);
        y += (float)TOP_STEP;
    }
    return y;
}

/* Lista os tipos atacantes cujo multiplicador contra (def1, def2) esta
 * entre minMult e maxMult (em quartos). comValor=1 inclui o "2x". */
static void listar_mult(char *dst, int dstSize, u8 def1, u8 def2, int minMult, int maxMult, int comValor) {
    int n = 0;
    int t;
    dst[0] = '\0';
    for (t = 0; t < NUM_TIPOS; t++) {
        u8 m = tipo_mult((u8)t, def1, def2);
        if (m >= minMult && m <= maxMult) {
            char pedaco[24];
            if (comValor) snprintf(pedaco, sizeof(pedaco), "%s %s", TIPO_NOMES[t], mult_texto(m));
            else snprintf(pedaco, sizeof(pedaco), "%s", TIPO_NOMES[t]);
            if (n > 0) strncat(dst, ", ", (size_t)(dstSize - (int)strlen(dst) - 1));
            strncat(dst, pedaco, (size_t)(dstSize - (int)strlen(dst) - 1));
            n++;
        }
    }
    if (n == 0) snprintf(dst, (size_t)dstSize, "-");
}

/* Um bloco de habilidade: nome + descricao em pt-BR. Pula se vazia. */
static float desenhar_habilidade(const char *rotulo, const char *nome, float y) {
    char buf[160];
    const char *desc;
    if (nome == NULL || nome[0] == '\0') return y;
    snprintf(buf, sizeof(buf), "%s: %s", rotulo, nome);
    drawTextLine(8.0f, y, buf, COL_YELLOW);
    desc = hab_descricao(nome);
    if (desc[0] != '\0') {
        y = escrever_quebrado(desc, 8.0f, y + (float)TOP_STEP, 62, COL_WHITE);
    } else {
        y += (float)TOP_STEP;
    }
    return y + 6.0f;
}

static void drawDetalhe(void) {
    int n = detalhe;
    const DispPoke *d = &dispLado[n];
    const GuiaResumo *g = &GUIA_RESUMO[d->dex];
    char buf[192];
    char buf2[192];
    float y;
    int total;

    total = (int)d->hp + d->atk + d->def + d->spa + d->spd + d->spe;

    /* Painel escuro sobre o fundo, para o texto ficar legivel. */
    C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 400.0f, 240.0f, COL_PANEL);

    snprintf(buf, sizeof(buf), "%s #%04d - Gen %d", d->nome, (int)d->dex, (int)d->gen);
    drawTextLine(8.0f, 6.0f, buf, COL_WHITE);
    if (d->vitrine) {
        drawTextLine(8.0f + (float)strlen(buf) * 6.0f + 6.0f, 6.0f, "[VITRINE]", COL_RED);
    }

    if (detalhePag == 0) {
        /* --- Pagina 0: Info --- */
        if (sprLado[n].ok && sprLado[n].img.tex != NULL && sprLado[n].img.subtex != NULL) {
            float scale = 88.0f / sprLado[n].img.subtex->width;
            C2D_DrawImageAt(sprLado[n].img, 8.0f, 22.0f, 0.5f, NULL, scale, scale);
        } else {
            C2D_DrawCircleSolid(52.0f, 66.0f, 0.4f, 40.0f, C2D_Color32(0x28, 0x3C, 0x5A, 0xFF));
            C2D_DrawCircleSolid(52.0f, 66.0f, 0.45f, 32.0f, C2D_Color32(0x0A, 0x10, 0x1C, 0xFF));
            drawTextLine(49.0f, 74.0f, "?", COL_WHITE);
        }
        if (d->tipo2 != T_NENHUM)
            snprintf(buf, sizeof(buf), "Tipos: %s / %s", TIPO_NOMES[d->tipo1], TIPO_NOMES[d->tipo2]);
        else
            snprintf(buf, sizeof(buf), "Tipos: %s", TIPO_NOMES[d->tipo1]);
        drawTextLine(104.0f, 22.0f, buf, COL_WHITE);
        if (d->altura_dm > 0)
            snprintf(buf, sizeof(buf), "Altura: %d.%d m   Peso: %d.%d kg",
                     (int)(d->altura_dm / 10), (int)(d->altura_dm % 10),
                     (int)(d->peso_hg / 10), (int)(d->peso_hg % 10));
        else
            snprintf(buf, sizeof(buf), "Altura: -   Peso: -");
        drawTextLine(104.0f, 35.0f, buf, COL_WHITE);
        snprintf(buf, sizeof(buf), "Total (BST): %d", total);
        drawTextLine(104.0f, 48.0f, buf, COL_WHITE);
        if (g->nature[0] != '\0') {
            snprintf(buf, sizeof(buf), "Sugestao: Nature %s", g->nature);
            y = escrever_quebrado(buf, 104.0f, 61.0f, 46, COL_CYAN);
            snprintf(buf, sizeof(buf), "Item: %s%s", g->item,
                     g->sugestao ? " (SUGESTAO)" : " (consagrado)");
            escrever_quebrado(buf, 104.0f, y, 46, COL_CYAN);
        } else {
            drawTextLine(104.0f, 61.0f, "Sugestao: -", COL_CYAN);
        }
        y = 112.0f;
        drawTextLine(8.0f, y, "Evolucao:", COL_YELLOW);
        y = escrever_quebrado(g->evol, 8.0f, y + (float)TOP_STEP, 62, COL_WHITE);
        listar_mult(buf2, sizeof(buf2), d->tipo1, d->tipo2, 8, 16, 1);
        snprintf(buf, sizeof(buf), "Fraco: %s", buf2);
        y = escrever_quebrado(buf, 8.0f, y + 3.0f, 62, COL_RED);
        listar_mult(buf2, sizeof(buf2), d->tipo1, d->tipo2, 1, 2, 1);
        snprintf(buf, sizeof(buf), "Resiste: %s", buf2);
        y = escrever_quebrado(buf, 8.0f, y, 62, COL_GREEN);
        listar_mult(buf2, sizeof(buf2), d->tipo1, d->tipo2, 0, 0, 0);
        snprintf(buf, sizeof(buf), "Imune: %s", buf2);
        escrever_quebrado(buf, 8.0f, y, 62, COL_GRAY);
        drawTextLine(8.0f, 226.0f, "L/R: Habilidades/Golpes   B: voltar", COL_GRAY);
    } else if (detalhePag == 1) {
        /* --- Pagina 1: Habilidades com descricao em pt-BR --- */
        snprintf(buf, sizeof(buf), "Habilidades de %s (oculta marcada)", d->nome);
        drawTextLine(8.0f, 6.0f, buf, COL_WHITE);
        y = 22.0f;
        y = desenhar_habilidade("Hab 1", d->hab1, y);
        y = desenhar_habilidade("Hab 2", d->hab2, y);
        y = desenhar_habilidade("Oculta", d->habH, y);
        if (d->hab2[0] == '\0' && d->habH[0] == '\0') {
            drawTextLine(8.0f, y, "(so uma habilidade)", COL_GRAY);
        }
        drawTextLine(8.0f, 226.0f, "L/R: Info/Golpes   B: voltar", COL_GRAY);
    } else {
        /* --- Pagina 2: Golpes (learnset completo, 16 por pagina) --- */
        u32 ini = LEARN_OFFSET[d->dex];
        u32 fim = LEARN_OFFSET[d->dex + 1];
        u32 totalGolpes = fim - ini;
        int paginas = (int)((totalGolpes + DET_MOVE_PER_PAGE - 1) / DET_MOVE_PER_PAGE);
        int i;
        if (paginas < 1) paginas = 1;
        if (detalheMovePage >= paginas) detalheMovePage = paginas - 1;
        if (detalheMovePage < 0) detalheMovePage = 0;
        snprintf(buf, sizeof(buf), "Golpes de %s (%d) - pag %d/%d",
                 d->nome, (int)totalGolpes, detalheMovePage + 1, paginas);
        drawTextLine(8.0f, 6.0f, buf, COL_WHITE);
        for (i = 0; i < DET_MOVE_PER_PAGE; i++) {
            u32 k = ini + (u32)(detalheMovePage * DET_MOVE_PER_PAGE + i);
            const char *nomeGolpe;
            float x, yy;
            if (k >= fim) break;
            nomeGolpe = NOME_GOLPE[LEARN_MOVES[k]];
            x = 8.0f + (float)(i % DET_MOVE_COLS) * 196.0f;
            yy = 26.0f + (float)(i / DET_MOVE_COLS) * (float)TOP_STEP;
            drawTextLine(x, yy, nomeGolpe ? nomeGolpe : "?", COL_WHITE);
        }
        drawTextLine(8.0f, 226.0f, "Cima/Baixo: paginas  L/R: Info/Hab  B: voltar", COL_GRAY);
    }
}

static void buildBotLines(void) {
    char buf[UI_MAX_LEN];
    char nL[16], nR[16];
    int i, idx;
    int maxRows;
    botLineCount = 0;

    if (detalhe >= 0) {
        snprintf(buf, sizeof(buf), "Detalhes: %s (pag %d/3)",
                 dispLado[detalhe].nome, detalhePag + 1);
        addLine(botLines, &botLineCount, buf, COL_YELLOW);
        addLine(botLines, &botLineCount, "L/R: Info/Hab/Golpes  B: voltar", COL_GRAY);
        addLine(botLines, &botLineCount, "Cima/Baixo: paginas de golpes", COL_GRAY);
    }

    addLine(botLines, &botLineCount, "Escolha 2 Pokemon para comparar:", COL_BLUE);

    if (lado[0].set) snprintf(nL, sizeof(nL), "%s", dispLado[0].nome);
    else snprintf(nL, sizeof(nL), "---");
    if (lado[1].set) snprintf(nR, sizeof(nR), "%s", dispLado[1].nome);
    else snprintf(nR, sizeof(nR), "---");
    snprintf(buf, sizeof(buf), "L1: %s | L2: %s", nL, nR);
    addLine(botLines, &botLineCount, buf, COL_WHITE);

    if (picker) {
        snprintf(buf, sizeof(buf), "Letra: %c - Cima/Baixo muda, A aplica, B cancela, X limpa", pickLetter);
        addLine(botLines, &botLineCount, buf, COL_YELLOW);
    } else if (msg[0] != '\0') {
        addLine(botLines, &botLineCount, msg, msgColor);
    } else {
        snprintf(buf, sizeof(buf), "%s %d/%d | Filtro: %c | R: Formas | L: -100",
                 (listMode == 0) ? "Especies" : "Formas",
                 (viewCount > 0) ? cursor + 1 : 0, viewCount,
                 filterLetter ? filterLetter : '-');
        addLine(botLines, &botLineCount, buf, COL_GRAY);
    }

    /* Nos detalhes cabem menos linhas da lista (3 linhas de cabecalho). */
    maxRows = (detalhe >= 0) ? 7 : BOT_LIST_ROWS;
    for (i = 0; i < maxRows; i++) {
        int vi = scroll + i;
        char mark;
        char sideTag[12] = "";
        char vitTagStr[16] = "";
        char nome[20];
        u32 cor = COL_WHITE;
        if (vi >= viewCount) break;
        idx = viewIdx[vi];
        mark = (vi == cursor) ? '>' : ' ';
        if (lado[0].set && lado[0].isForma == listMode && lado[0].idx == idx)
            strncat(sideTag, " [1]", sizeof(sideTag) - strlen(sideTag) - 1);
        if (lado[1].set && lado[1].isForma == listMode && lado[1].idx == idx)
            strncat(sideTag, " [2]", sizeof(sideTag) - strlen(sideTag) - 1);
        if (vitrine_da_entrada(listMode, idx))
            snprintf(vitTagStr, sizeof(vitTagStr), " [VITRINE]");
        snprintf(nome, sizeof(nome), "%s", nome_da_entrada(listMode, idx));
        if (vi == cursor) cor = COL_YELLOW;
        else if (sideTag[0] != '\0') cor = COL_GREEN;
        snprintf(buf, sizeof(buf), "%c#%04d %-18s%s%s", mark,
                 (int)dex_da_entrada(listMode, idx), nome, sideTag, vitTagStr);
        addLine(botLines, &botLineCount, buf, cor);
    }
    if (viewCount == 0) {
        addLine(botLines, &botLineCount, "Nada com essa letra. X limpa o filtro.", COL_RED);
    }

    addLine(botLines, &botLineCount, "A: lado/detalhes  X: limpar  Y: letra", COL_GRAY);
    addLine(botLines, &botLineCount, "SEL: trocar  B: voltar  START: HOME", COL_GRAY);
}

/* ---------- desenho ---------- */
static void drawSpriteOuPlaceholder(int n, float x, float y) {
    float cx = x + (float)SPRITE_PX / 2.0f;
    float cy = y + (float)SPRITE_PX / 2.0f;
    float scale;
    if (sprLado[n].ok && sprLado[n].img.tex != NULL && sprLado[n].img.subtex != NULL) {
        scale = (float)SPRITE_PX / sprLado[n].img.subtex->width;
        C2D_DrawImageAt(sprLado[n].img, x, y, 0.5f, NULL, scale, scale);
    } else {
        C2D_DrawCircleSolid(cx, cy, 0.4f, 17.0f, C2D_Color32(0x28, 0x3C, 0x5A, 0xFF));
        C2D_DrawCircleSolid(cx, cy, 0.45f, 13.0f, C2D_Color32(0x0A, 0x10, 0x1C, 0xFF));
        drawTextLine(cx - 3.0f, cy + 5.0f, "?", COL_WHITE);
    }
}

static void drawUI(void) {
    int i;
    if (needRedraw) {
        buildBotLines();
        needRedraw = 0;
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topTarget, C2D_Color32(0x0A, 0x10, 0x1C, 0xFF));
    C2D_TargetClear(botTarget, C2D_Color32(0x0A, 0x10, 0x1C, 0xFF));

    /* Tela de cima. */
    C2D_SceneBegin(topTarget);
    if (bgOk) {
        C2D_DrawImageAt(imgTop, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f);
    }
    if (detalhe >= 0) {
        drawDetalhe();
    } else {
        drawTextLine(132.0f, 18.0f, "Pokemon Comparator", COL_WHITE);
        drawSpriteOuPlaceholder(0, 8.0f, 1.0f);
        drawSpriteOuPlaceholder(1, 352.0f, 1.0f);
        C2D_DrawRectSolid(0.0f, (float)TOP_PANEL_Y, 0.1f, 400.0f, 198.0f, COL_PANEL);
        drawTopColumns();
    }

    /* Tela de baixo. */
    C2D_SceneBegin(botTarget);
    if (bgOk) {
        C2D_DrawImageAt(imgBot, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f);
    }
    C2D_DrawRectSolid(0.0f, 0.0f, 0.1f, 320.0f, 240.0f, COL_PANEL);
    for (i = 0; i < botLineCount; i++) {
        drawTextLine(8.0f, 8.0f + 13.0f + (float)i * (float)BOT_STEP,
                     botLines[i].text, botLines[i].color);
    }
    C3D_FrameEnd(0);
}

/* ---------- main ---------- */
int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(UI_MAX_LINES * 64);

    /* Monta o romfs embutido (.3dsx/.cia): os sprites dos 1.025
     * Pokémon vivem em romfs:/sprites/ (ver sprite.c). Sem romfs,
     * só os sprites do SD aparecem; sem eles, placeholder. */
    romfsInit();

    /* Musica de fundo em loop (romfs:/bgm.wav via NDSP, ver bgm.c).
     * Se o DSP nao estiver disponivel, fica em silencio e o app
     * continua igual. */
    bgm_init();

    /* Backgrounds embutidos (top.png / bottom.png via tex3ds/bin2o).
     * Se falhar, o fundo fica azul-escuro sólido (bgOk = 0). */
    sheet = C2D_SpriteSheetLoadFromMem(sprites_t3x, sprites_t3x_size);
    if (sheet != NULL) {
        C2D_Image img;
        img = C2D_SpriteSheetGetImage(sheet, 0);
        if (img.tex != NULL) { imgTop = img; }
        img = C2D_SpriteSheetGetImage(sheet, 1);
        if (img.tex != NULL) { imgBot = img; }
        bgOk = (imgTop.tex != NULL && imgBot.tex != NULL) ? 1 : 0;
    }

    msgColor = COL_GREEN;
    snprintf(msg, sizeof(msg), "Escolha 2 Pokemon na tela de baixo.");
    rebuildView();
    drawUI();

    while (aptMainLoop()) {
        u32 kDown;
        hidScanInput();
        kDown = hidKeysDown();
        if (kDown) {
            if (kDown & KEY_START) {
                msgColor = COL_YELLOW;
                snprintf(msg, sizeof(msg), "Indo pro HOME... (feche com X)");
                needRedraw = 1;
                drawUI();
                aptJumpToHomeMenu();
                needRedraw = 1;
            }
            if (detalhe >= 0) {
                /* Pagina de detalhes: L/R troca a pagina, Cima/Baixo
                 * passa as paginas de golpes, B volta a comparacao. */
                if (kDown & KEY_B) {
                    detalhe = -1;
                    snprintf(msg, sizeof(msg), "Voltou a comparacao.");
                    msgColor = COL_GREEN;
                    needRedraw = 1;
                }
                if (kDown & KEY_L) {
                    detalhePag = (detalhePag + 2) % 3;
                    detalheMovePage = 0;
                    needRedraw = 1;
                }
                if (kDown & KEY_R) {
                    detalhePag = (detalhePag + 1) % 3;
                    detalheMovePage = 0;
                    needRedraw = 1;
                }
                if (kDown & KEY_DUP) {
                    if (detalhePag == 2 && detalheMovePage > 0) detalheMovePage--;
                    needRedraw = 1;
                }
                if (kDown & KEY_DDOWN) {
                    if (detalhePag == 2) detalheMovePage++;
                    needRedraw = 1;
                }
            } else if (picker) {
                if (kDown & KEY_DUP) {
                    pickLetter = (pickLetter == 'A') ? 'Z' : (char)(pickLetter - 1);
                    needRedraw = 1;
                }
                if (kDown & KEY_DDOWN) {
                    pickLetter = (pickLetter == 'Z') ? 'A' : (char)(pickLetter + 1);
                    needRedraw = 1;
                }
                if (kDown & KEY_A) {
                    filterLetter = pickLetter;
                    picker = 0;
                    cursor = 0; scroll = 0;
                    rebuildView();
                    snprintf(msg, sizeof(msg), "Filtro: %c (%d)", filterLetter, viewCount);
                    msgColor = COL_YELLOW;
                    needRedraw = 1;
                }
                if (kDown & KEY_B) {
                    picker = 0;
                    snprintf(msg, sizeof(msg), "Busca por letra cancelada.");
                    msgColor = COL_GRAY;
                    needRedraw = 1;
                }
                if (kDown & KEY_X) {
                    filterLetter = 0;
                    picker = 0;
                    cursor = 0; scroll = 0;
                    rebuildView();
                    snprintf(msg, sizeof(msg), "Filtro limpo.");
                    msgColor = COL_GREEN;
                    needRedraw = 1;
                }
            } else {
                if (kDown & KEY_DUP) {
                    if (viewCount > 0) cursor = (cursor + viewCount - 1) % viewCount;
                    msg[0] = '\0';
                    ajustar_scroll();
                    needRedraw = 1;
                }
                if (kDown & KEY_DDOWN) {
                    if (viewCount > 0) cursor = (cursor + 1) % viewCount;
                    msg[0] = '\0';
                    ajustar_scroll();
                    needRedraw = 1;
                }
                if (kDown & KEY_DLEFT) {
                    cursor -= 10;
                    if (cursor < 0) cursor = 0;
                    msg[0] = '\0';
                    ajustar_scroll();
                    needRedraw = 1;
                }
                if (kDown & KEY_DRIGHT) {
                    cursor += 10;
                    if (cursor >= viewCount) cursor = (viewCount > 0) ? viewCount - 1 : 0;
                    msg[0] = '\0';
                    ajustar_scroll();
                    needRedraw = 1;
                }
                if (kDown & KEY_L) {
                    cursor -= 100;
                    if (cursor < 0) cursor = 0;
                    msg[0] = '\0';
                    ajustar_scroll();
                    needRedraw = 1;
                }
                if (kDown & KEY_A) {
                    selecionar_atual();
                    needRedraw = 1;
                }
                if (kDown & KEY_X) {
                    limpar_lados();
                    needRedraw = 1;
                }
                if (kDown & KEY_Y) {
                    picker = 1;
                    pickLetter = filterLetter ? filterLetter : 'A';
                    needRedraw = 1;
                }
                if (kDown & KEY_B) {
                    if (lado[1].set) {
                        sprite_liberar(&sprLado[1]);
                        lado[1].set = 0;
                        memset(&dispLado[1], 0, sizeof(DispPoke));
                        snprintf(msg, sizeof(msg), "Lado 2 limpo.");
                        msgColor = COL_GREEN;
                    } else if (lado[0].set) {
                        sprite_liberar(&sprLado[0]);
                        lado[0].set = 0;
                        memset(&dispLado[0], 0, sizeof(DispPoke));
                        snprintf(msg, sizeof(msg), "Lado 1 limpo.");
                        msgColor = COL_GREEN;
                    } else {
                        snprintf(msg, sizeof(msg), "Nada pra voltar. START vai ao HOME.");
                        msgColor = COL_GRAY;
                    }
                    needRedraw = 1;
                }
                if (kDown & KEY_R) {
                    listMode = listMode ? 0 : 1;
                    cursor = 0; scroll = 0;
                    rebuildView();
                    snprintf(msg, sizeof(msg), "Lista: %s (%d)",
                             (listMode == 0) ? "Especies" : "Formas", viewCount);
                    msgColor = COL_YELLOW;
                    needRedraw = 1;
                }
                if (kDown & KEY_SELECT) {
                    trocar_lados();
                    needRedraw = 1;
                }
            }
        }
        drawUI();
        gspWaitForVBlank();
    }

    sprite_liberar(&sprLado[0]);
    sprite_liberar(&sprLado[1]);
    if (sheet != NULL) C2D_SpriteSheetFree(sheet);
    if (textBuf != NULL) C2D_TextBufDelete(textBuf);
    bgm_exit();
    romfsExit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
