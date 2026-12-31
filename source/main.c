/* Pokemon Comparator para Nintendo 3DS — por DarknessMetal7.
 *
 * RECONSTRUCAO OPCAO A (estilo PKSM, mesmos controles/layout da
 * Pokedex 3DS edition): a versao anterior funcionava, mas a lista
 * de texto da tela de baixo era apertada e os sprites saiam cinza
 * (canais trocados no upload da textura — correcao em sprite.c).
 * Agora:
 *  - Tela de baixo: grade de toque 6x5 (30 Pokemon), celula limpa
 *    so com sprite grande (~40px) + numero; cursor com moldura
 *    ciano/amarela; selo verde/roxo marca quem ja e o Lado 1/2;
 *    barrinha lateral de rolagem tocavel/arrastavel; botoes
 *    Buscar/Formas/Limpar/Ajuda.
 *  - Tela de cima: comparacao A/B lado a lado — cartao de cada
 *    lado com sprite grande, nome, numero, tipos, habilidades e
 *    golpes principais; abaixo, os 6 stats + total com barras e
 *    o VENCEDOR de cada stat em verde, e a vantagem de tipo
 *    (melhor STAB de cada lado). O lado ainda vazio mostra a
 *    PREVIA grande do Pokemon sob o cursor da grade (moldura
 *    amarela, "A: escolher"), para decidir antes de confirmar.
 *  - Pagina de detalhes (A num Pokemon ja escolhido): Info
 *    (altura, peso, BST, tipos, evolucao, sugestao nature/item,
 *    fraquezas/resistencias/imunidades), Habilidades com a
 *    descricao em pt-BR e TODOS os golpes; abas de toque na
 *    tela de baixo.
 * Este app NAO edita saves e NAO injeta nada: ele so compara.
 * Por isso NAO ha contorno vermelho nem texto de vitrine aqui
 * (contorno vermelho e so para editores de save, Editor/Cloner):
 * especies/formas de qualquer geracao aparecem iguais as demais.
 *
 * Botoes (convencoes do PKSM, iguais aos da Pokedex):
 *  D-pad/Circle Pad: cursor na grade | A: escolher p/ o Lado 1,
 *  depois Lado 2 (A num ja escolhido abre os detalhes) | Toque:
 *  1o seleciona, 2o no mesmo Pokemon age como o A | L/R: rolar a
 *  grade de pagina; nos detalhes, trocar de aba | D-pad esq/dir
 *  nos detalhes: trocar de aba (igual L/R) | Y: buscar por letra
 *  | X: limpar a selecao | SELECT: trocar os lados | B: voltar
 *  (limpa o ultimo lado; sem nada, pede confirmacao p/ sair) |
 *  START: minimizar para o HOME Menu (sem fechar).
 *
 * Formas: lista completa de 297 (regionais, Mega, Gigantamax e
 * demais — mesma tabela/ordem da Pokedex), com sprite proprio
 * embutido em 289 delas (romfs:/sprites/formas/%03d.png, indice
 * global); as 8 montarias Koraidon/Miraidon sem sprite na fonte
 * mostram o sprite da especie base, com aviso nos detalhes.
 * Sprites EMBUTIDOS no romfs (tools/sprites.zip + build.yml):
 * cache por pagina da grade (30 pre-reduzidos a 48px, textura
 * 64x64 = 16 KB cada, ~480 KB) + sprites grandes do cursor e
 * dos 2 lados (96px, 64 KB cada). Nada e decodificado a cada
 * movimento: so quando a pagina/lista muda (grade), o cursor
 * muda (previa) ou um lado muda. Musica dubstep-metal em loop
 * (romfs:/bgm.wav via NDSP, source/bgm.c) e banner.wav do .cia
 * seguem como estavam. Texto em ASCII (sem acentos): a fonte
 * padrao do 3DS pode nao renderizar acentos. */

#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wformat-extra-args"
#include <3ds.h>
#include <citro2d.h>
#include "sprites_t3x.h" /* Gerada pelo bin2o no build. */
#include "data.h"
#include "dados_extra.h"
#include "sprite.h" /* sprites embutidos no romfs (source/sprite.c) */
#include "bgm.h"    /* musica de fundo em loop via NDSP (source/bgm.c) */
#include "logo_som.h"
#include "logo_efeito.h" /* fade/zoom/brilho da logo */ /* riff oficial da logo Team Darkness Metal */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Paleta preto+roxo (Umbreon), a mesma da Pokedex. */
#define COL_RED     C2D_Color32(255, 82, 82, 255)
#define COL_GREEN   C2D_Color32(82, 230, 142, 255)
#define COL_YELLOW  C2D_Color32(255, 214, 64, 255)
#define COL_CYAN    C2D_Color32(72, 224, 255, 255)
#define COL_WHITE   C2D_Color32(248, 246, 255, 255)
#define COL_GRAY    C2D_Color32(190, 181, 220, 255)
#define COL_PURPLE  C2D_Color32(147, 82, 255, 255)
#define COL_VIOLET  C2D_Color32(196, 132, 255, 255)
#define COL_BG      C2D_Color32(7, 5, 18, 255)
#define COL_OVERLAY C2D_Color32(7, 5, 18, 205)
#define COL_PANEL   C2D_Color32(18, 13, 38, 242)
#define COL_PANEL2  C2D_Color32(27, 18, 54, 242)
#define COL_LINE    C2D_Color32(91, 55, 160, 255)
#define COL_DARKTXT C2D_Color32(8, 6, 18, 255)
#define COL_BARBG   C2D_Color32(45, 35, 76, 255)
#define COL_BARLOSE C2D_Color32(138, 148, 166, 255)

/* Cores oficiais dos tipos (RGB). C2D_Color32 nao e expressao
 * constante: tabela de bytes + helper em runtime. */
static const u8 TIPO_RGB[NUM_TIPOS][3] = {
    {168, 167, 122}, {194, 46, 40},   {169, 143, 243}, {163, 62, 161},
    {226, 191, 101}, {182, 161, 54},  {166, 185, 26},  {115, 87, 151},
    {183, 183, 206}, {238, 129, 48},  {99, 144, 240},  {122, 199, 76},
    {247, 208, 44},  {249, 85, 135},  {150, 217, 214}, {111, 53, 252},
    {112, 87, 70},   {214, 133, 173},
};
static u32 tipoCor(u8 t) {
    const u8 *c = TIPO_RGB[t % NUM_TIPOS];
    return C2D_Color32(c[0], c[1], c[2], 255);
}

/* ---------- dados de exibicao (especie ou forma, unificado) ---------- */
typedef struct {
    u16 dex;
    char nome[32];
    u8 tipo1, tipo2;
    char hab1[24], hab2[24], habH[24];
    u8 hp, atk, def, spa, spd, spe;
    char golpes[4][24];
    u8 gen;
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
    /* Formas usam altura/peso da especie base (aproximacao; ver README). */
    d->altura_dm = ALTURA_DM[f->dex];
    d->peso_hg = PESO_HG[f->dex];
}

static int disp_total(const DispPoke *d) {
    return (int)d->hp + d->atk + d->def + d->spa + d->spd + d->spe;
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
    *tipo = at->tipo1; *mult = m1;
    if (at->tipo2 != T_NENHUM) {
        u8 m2 = tipo_mult(at->tipo2, df->tipo1, df->tipo2);
        if (m2 > m1) { *tipo = at->tipo2; *mult = m2; }
    }
}

/* ---------- estado ---------- */
static int listMode = 0; /* 0 = especies, 1 = formas */
static int viewIdx[1025];
static int viewCount = 0;
static int viewVersao = 0; /* muda a cada rebuild (invalida cache da grade) */
static int cursor = 0;     /* posicao dentro da lista filtrada */
static char filterLetter = 0; /* 0 = sem filtro, senao 'A'..'Z' */
static int picker = 0;
static char pickLetter = 'A';
static int ajudaFixa = 0;
static int needConfirmExit = 0;
static int sair = 0;
static int romfsOk = 0;

typedef struct { int set; int isForma; int idx; } Lado;
static Lado lado[2];
static Sprite sprLado[2];
static int sprLadoEhBase[2]; /* forma sem sprite proprio: base */
static DispPoke dispLado[2]; /* ultimo DispPoke resolvido de cada lado */

/* Previa do cursor (lado vazio da comparacao + sprite grande). */
static DispPoke dispCursor;
static int dispCursorValido = 0;
static int dispCursorModo = -1;
static int dispCursorIdx = -1;

/* Pagina de detalhes: -1 = desligada, 0/1 = lado em detalhes.
 * detalhePag: 0 = Info, 1 = Habilidades, 2 = Golpes. */
static int detalhe = -1;
static int detalhePag = 0;
static int detalheMovePage = 0;
#define DET_MOVE_COLS 2
#define DET_MOVE_ROWS 8
#define DET_MOVE_PER_PAGE (DET_MOVE_COLS * DET_MOVE_ROWS)

static char msg[128] = "";
static u32 msgColor;
static void setMsg(const char *m, u32 color) {
    snprintf(msg, sizeof(msg), "%s", m);
    msgColor = color;
}

/* ---------- interface grafica (citro2d, helpers da Pokedex) ---------- */
static C3D_RenderTarget *topTarget = NULL;
static C3D_RenderTarget *botTarget = NULL;
static C2D_SpriteSheet sheet = NULL;
static C2D_Image imgTop;
static C2D_Image imgBot;
static C2D_Image imgLogo; /* logo Team Darkness Metal: ultimo indice do atlas (2) */
static int bgOk = 0;
static int logoOk = 0;
static C2D_TextBuf textBuf = NULL;
/* Profundidades: texto (0.75) acima de sprite (0.6), selos (0.65) e
 * molduras; dialogos sobem painel/texto acima do overlay (0.85). */
static float uiPainelZ = 0.2f;
static float uiTextoZ = 0.75f;

static float larguraTexto(const char *texto, float escala) {
    C2D_Text t;
    float w = 0.0f, h = 0.0f;
    if (textBuf == NULL) return (float)strlen(texto) * 15.0f * escala;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, texto);
    C2D_TextOptimize(&t);
    C2D_TextGetDimensions(&t, escala, escala, &w, &h);
    return w;
}
static void desenharTexto(const char *texto, float x, float y, float escala, u32 cor) {
    C2D_Text t;
    if (textBuf == NULL || texto[0] == '\0') return;
    C2D_TextBufClear(textBuf);
    C2D_TextParse(&t, textBuf, texto);
    C2D_TextOptimize(&t);
    C2D_DrawText(&t, C2D_WithColor, x, y, uiTextoZ, escala, escala, cor);
}
static void desenharTextoCentro(const char *texto, float cx, float y, float escala, u32 cor) {
    desenharTexto(texto, cx - larguraTexto(texto, escala) / 2.0f, y, escala, cor);
}
static void desenharTextoDireita(const char *texto, float xDir, float y, float escala, u32 cor) {
    desenharTexto(texto, xDir - larguraTexto(texto, escala), y, escala, cor);
}
static void desenharTextoCentroFit(const char *texto, float cx, float y,
                                   float maxW, float escala, u32 cor) {
    while (escala > 0.30f && larguraTexto(texto, escala) > maxW) escala -= 0.03f;
    desenharTextoCentro(texto, cx, y, escala, cor);
}
static void desenharTextoFitEsq(const char *texto, float x, float y,
                                float maxW, float escala, u32 cor) {
    while (escala > 0.28f && larguraTexto(texto, escala) > maxW) escala -= 0.03f;
    desenharTexto(texto, x, y, escala, cor);
}
static void moldura(float x, float y, float w, float h, u32 cor, float esp) {
    float z = uiPainelZ + 0.48f;
    if (z > 0.93f) z = 0.93f;
    C2D_DrawRectSolid(x, y, z, w, esp, cor);
    C2D_DrawRectSolid(x, y + h - esp, z, w, esp, cor);
    C2D_DrawRectSolid(x, y, z, esp, h, cor);
    C2D_DrawRectSolid(x + w - esp, y, z, esp, h, cor);
}
static void painel(float x, float y, float w, float h, u32 fill, u32 borda) {
    C2D_DrawRectSolid(x, y, uiPainelZ, w, h, fill);
    moldura(x, y, w, h, borda, 1.0f);
}
static void botao(float x, float y, float w, float h, const char *rotulo, int ativo) {
    painel(x, y, w, h, ativo ? COL_PURPLE : COL_PANEL2, ativo ? COL_CYAN : COL_LINE);
    desenharTextoCentroFit(rotulo, x + w / 2.0f, y + h / 2.0f - 7.0f, w - 6.0f,
                           0.48f, COL_WHITE);
}
static float pilulaTipo(float x, float y, u8 tipo) {
    char rot[20];
    float w;
    snprintf(rot, sizeof(rot), "%s", TIPO_NOMES[tipo % NUM_TIPOS]);
    w = larguraTexto(rot, 0.42f) + 16.0f;
    C2D_DrawRectSolid(x, y, 0.4f, w, 17.0f, tipoCor(tipo));
    desenharTextoCentro(rot, x + w / 2.0f, y + 2.0f, 0.42f, COL_DARKTXT);
    return w;
}
static void cabecalho(float largura, const char *titulo, const char *sub) {
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, largura, 34.0f, C2D_Color32(13, 8, 31, 245));
    C2D_DrawRectSolid(0.0f, 34.0f, 0.15f, largura, 2.0f, COL_PURPLE);
    {
        float escala = 0.62f;
        float livre = largura - 20.0f -
                      ((sub != NULL && sub[0] != '\0') ? larguraTexto(sub, 0.45f) + 12.0f : 0.0f);
        while (escala > 0.34f && larguraTexto(titulo, escala) > livre) escala -= 0.03f;
        desenharTexto(titulo, 10.0f, 6.0f, escala, COL_WHITE);
    }
    if (sub != NULL && sub[0] != '\0') {
        desenharTextoDireita(sub, largura - 10.0f, 10.0f, 0.45f, COL_GRAY);
    }
}
static void rodape(float largura, const char *texto, u32 cor) {
    C2D_DrawRectSolid(0.0f, 218.0f, 0.15f, largura, 22.0f, C2D_Color32(11, 7, 27, 245));
    C2D_DrawRectSolid(0.0f, 218.0f, 0.15f, largura, 1.0f, COL_LINE);
    desenharTextoCentroFit(texto, largura / 2.0f, 221.0f, largura - 12.0f, 0.42f, cor);
}
static void desenharFundo(C2D_Image img, float largura) {
    if (bgOk != 0) C2D_DrawImageAt(img, 0.0f, 0.0f, 0.0f, NULL, 1.0f, 1.0f);
    else C2D_DrawRectSolid(0.0f, 0.0f, 0.0f, largura, 240.0f, COL_BG);
    C2D_DrawRectSolid(0.0f, 0.0f, 0.05f, largura, 240.0f, COL_OVERLAY);
}

/* ---------- lista (especies ou formas, com filtro por letra) ---------- */
static const char *nome_da_entrada(int modo, int idx) {
    if (modo == 0) return POKEDEX[idx].nome;
    return POKE_FORMAS[idx].nome;
}
static u16 dex_da_entrada(int modo, int idx) {
    if (modo == 0) return POKEDEX[idx].dex;
    return POKE_FORMAS[idx].dex;
}
static u8 tipo_da_entrada(int modo, int idx) {
    if (modo == 0) return POKEDEX[idx].tipo1;
    return POKE_FORMAS[idx].tipo1;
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
    viewVersao++;
}

/* --- Sprites: cache da pagina da grade + sprite grande do cursor ---
 * Grade 6x5 = 30 pre-reduzidos a 48px (16 KB cada, ~480 KB); o
 * cache so recarrega quando a pagina OU a lista muda. O sprite
 * grande do cursor (previa) e os dos 2 lados sao 96px (64 KB). */
#define GRID_COLS 6
#define GRID_ROWS 5
#define GRID_PER_PAGE (GRID_COLS * GRID_ROWS)
#define GRADE_MAX_SPRITES 30
#define GRADE_SPRITE_MAX 48
static Sprite gradeSprites[GRADE_MAX_SPRITES];
static int gradeSpritesPagina = -1;
static int gradeSpritesVersao = -1;
static Sprite spriteGrande;
static u16 spriteGrandeDex = 0;
static int spriteGrandeForma = -1; /* -1 especie, >=0 indice da forma */

static int paginaAtual(void) {
    if (viewCount <= 0) return 0;
    return cursor / GRID_PER_PAGE;
}
static int totalPaginas(void) {
    if (viewCount <= 0) return 1;
    return (viewCount + GRID_PER_PAGE - 1) / GRID_PER_PAGE;
}

static void carregarPaginaGrade(void) {
    int pagina = paginaAtual();
    int base, i;
    if (gradeSpritesPagina == pagina && gradeSpritesVersao == viewVersao) return;
    /* Saida sem crash (2026-12-22, mesmo defeito do Editor):
     * sincronizar a GPU antes de apagar textura/target. */
    C3D_FrameSync();
    for (i = 0; i < GRADE_MAX_SPRITES; i++) sprite_liberar(&gradeSprites[i]);
    base = pagina * GRID_PER_PAGE;
    for (i = 0; i < GRADE_MAX_SPRITES; i++) {
        int pos = base + i;
        if (pos >= viewCount) break;
        if (listMode == 1) {
            /* Sprite proprio da forma; sem ele (8 montarias), base. */
            if (!sprite_carregar_forma_reduzido(viewIdx[pos],
                                                &gradeSprites[i],
                                                GRADE_SPRITE_MAX))
                sprite_carregar_reduzido(
                    dex_da_entrada(listMode, viewIdx[pos]),
                    &gradeSprites[i], GRADE_SPRITE_MAX);
        } else {
            sprite_carregar_reduzido(dex_da_entrada(listMode, viewIdx[pos]),
                                     &gradeSprites[i], GRADE_SPRITE_MAX);
        }
    }
    gradeSpritesPagina = pagina;
    gradeSpritesVersao = viewVersao;
}

static const Sprite *spriteDaGrade(int pos) {
    int idx;
    if (gradeSpritesPagina != paginaAtual() || gradeSpritesVersao != viewVersao) return NULL;
    idx = pos - gradeSpritesPagina * GRID_PER_PAGE;
    if (idx < 0 || idx >= GRADE_MAX_SPRITES) return NULL;
    if (gradeSprites[idx].ok == 0) return NULL;
    return &gradeSprites[idx];
}

/* Garante a previa do cursor (dados + sprite grande); so recarrega
 * quando o Pokemon sob o cursor muda. */
static void garantirCursor(void) {
    int idx;
    u16 dex;
    if (viewCount <= 0) {
        dispCursorValido = 0;
        if (spriteGrandeDex != 0) {
            sprite_liberar(&spriteGrande);
            spriteGrandeDex = 0;
            spriteGrandeForma = -1;
        }
        return;
    }
    idx = viewIdx[cursor];
    if (!dispCursorValido || dispCursorModo != listMode || dispCursorIdx != idx) {
        if (listMode == 1) disp_de_forma(idx, &dispCursor);
        else disp_de_especie(idx, &dispCursor);
        dispCursorValido = 1;
        dispCursorModo = listMode;
        dispCursorIdx = idx;
    }
    dex = dispCursor.dex;
    {
        int forma = (listMode == 1) ? idx : -1;
        if (dex != spriteGrandeDex || forma != spriteGrandeForma) {
            sprite_liberar(&spriteGrande);
            spriteGrandeDex = dex;
            spriteGrandeForma = forma;
            if (forma < 0 || !sprite_carregar_forma(forma, &spriteGrande))
                sprite_carregar(dex, &spriteGrande);
        }
    }
}

static void desenharEmblema(u8 tipo, float cx, float cy, float raio) {
    C2D_DrawCircleSolid(cx, cy, 0.6f, raio, tipoCor(tipo));
    C2D_DrawCircleSolid(cx, cy, 0.7f, raio * 0.45f, COL_WHITE);
    C2D_DrawCircleSolid(cx, cy, 0.8f, raio * 0.2f, C2D_Color32(30, 30, 30, 255));
}
static void desenharSprite(const Sprite *sp, u8 tipo, float cx, float cy, float tamanho) {
    if (sp != NULL && sp->ok != 0 && sp->img.subtex != NULL) {
        C2D_Image img = sp->img;
        float w = (float)img.subtex->width;
        float h = (float)img.subtex->height;
        float maior = (w > h) ? w : h;
        float s = (maior > 0.0f) ? tamanho / maior : 1.0f;
        C2D_DrawImageAt(img, cx - (w * s) / 2.0f, cy - (h * s) / 2.0f, 0.6f, NULL, s, s);
        return;
    }
    desenharEmblema(tipo, cx, cy, tamanho / 2.0f);
}

/* Geometria da grade (tela de baixo) — uma fonte so para desenho
 * e toque, identica a da Pokedex. Celula 48x35, sprite de 40px
 * centrado; a grade ocupa x=3..301 e a barrinha fica em x=305. */
#define GRADE_X0 3.0f
#define GRADE_Y0 26.0f
#define GRADE_CW 50.0f
#define GRADE_CH 37.0f
#define GRADE_CELL_W 48.0f
#define GRADE_CELL_H 35.0f
#define GRADE_SPRITE_TAM 40.0f
#define BARRA_X 305.0f
#define BARRA_Y GRADE_Y0
#define BARRA_W 11.0f
#define BARRA_H (GRID_ROWS * GRADE_CH - 2.0f)
static void retCelula(int i, float *x, float *y) {
    *x = GRADE_X0 + (float)(i % GRID_COLS) * GRADE_CW;
    *y = GRADE_Y0 + (float)(i / GRID_COLS) * GRADE_CH;
}
/* Botoes de acao da grade (Buscar/Formas/Limpar/Ajuda). */
static void retBotaoLista(int i, float *x, float *y, float *w, float *h) {
    *x = 5.0f + (float)i * 78.0f; *y = 214.0f; *w = 74.0f; *h = 22.0f;
}
/* Abas dos detalhes (Info/Habilidades/Golpes/Voltar). */
static void retAbaDetalhe(int i, float *x, float *y, float *w, float *h) {
    *x = 5.0f + (float)i * 78.0f; *y = 40.0f; *w = 74.0f; *h = 24.0f;
}
/* Botoes do seletor de letra (<, >, Aplicar, Limpar). */
static void retBotaoLetra(int i, float *x, float *y, float *w, float *h) {
    static const float xs[4] = {50.0f, 96.0f, 142.0f, 218.0f};
    static const float ws[4] = {40.0f, 40.0f, 70.0f, 52.0f};
    *x = xs[i]; *y = 148.0f; *w = ws[i]; *h = 26.0f;
}

/* ---------- acoes ---------- */
static void selecionarCursor(int pos) {
    if (viewCount <= 0) { cursor = 0; return; }
    if (pos < 0) pos = 0;
    if (pos >= viewCount) pos = viewCount - 1;
    if (pos != cursor) {
        cursor = pos;
        msg[0] = '\0';
    }
    needConfirmExit = 0;
}

/* Rola a grade para a pagina pedida (L/R e barrinha), mantendo a
 * mesma posicao dentro da pagina quando possivel. */
static int rolarParaPagina(int pagina) {
    int pos;
    if (viewCount <= 0) return 0;
    if (pagina < 0) pagina = 0;
    if (pagina >= totalPaginas()) pagina = totalPaginas() - 1;
    if (pagina == paginaAtual()) return 0;
    pos = pagina * GRID_PER_PAGE + (cursor % GRID_PER_PAGE);
    if (pos >= viewCount) pos = viewCount - 1;
    selecionarCursor(pos);
    return 1;
}
static void rolarGrade(int dir) {
    if (!rolarParaPagina(paginaAtual() + dir)) {
        setMsg(dir < 0 ? "Ja esta na primeira pagina."
                       : "Ja esta na ultima pagina.", COL_GRAY);
    }
    needConfirmExit = 0;
}

static void carregar_sprite_lado(int n) {
    sprite_liberar(&sprLado[n]);
    sprLadoEhBase[n] = 0;
    if (!lado[n].set) return;
    if (lado[n].isForma &&
        sprite_carregar_forma(lado[n].idx, &sprLado[n]))
        return; /* sprite proprio da forma */
    /* Especie, ou forma sem sprite na fonte (8 montarias). */
    sprLadoEhBase[n] = lado[n].isForma;
    sprite_carregar(dex_da_entrada(lado[n].isForma, lado[n].idx), &sprLado[n]);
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
    char buf[96];
    if (viewCount == 0) {
        setMsg("Nada com essa letra. X limpa o filtro.", COL_RED);
        return;
    }
    idx = viewIdx[cursor];
    /* A num Pokemon ja escolhido abre a pagina de DETALHES dele. */
    if (lado[0].set && lado[0].isForma == listMode && lado[0].idx == idx) {
        detalhe = 0; detalhePag = 0; detalheMovePage = 0;
        snprintf(buf, sizeof(buf), "Detalhes: %s (B volta)", dispLado[0].nome);
        setMsg(buf, COL_YELLOW);
        return;
    }
    if (lado[1].set && lado[1].isForma == listMode && lado[1].idx == idx) {
        detalhe = 1; detalhePag = 0; detalheMovePage = 0;
        snprintf(buf, sizeof(buf), "Detalhes: %s (B volta)", dispLado[1].nome);
        setMsg(buf, COL_YELLOW);
        return;
    }
    if (!lado[0].set) {
        lado[0].set = 1; lado[0].isForma = listMode; lado[0].idx = idx;
        resolver_lado(0);
        carregar_sprite_lado(0);
        snprintf(buf, sizeof(buf), "Lado 1 = %s. Agora escolha o Lado 2.", dispLado[0].nome);
        setMsg(buf, COL_GREEN);
    } else {
        lado[1].set = 1; lado[1].isForma = listMode; lado[1].idx = idx;
        resolver_lado(1);
        carregar_sprite_lado(1);
        snprintf(buf, sizeof(buf), "Lado 2 = %s. A nele abre os detalhes.", dispLado[1].nome);
        setMsg(buf, COL_GREEN);
    }
    needConfirmExit = 0;
}

static void limpar_lados(void) {
    int i;
    detalhe = -1;
    for (i = 0; i < 2; i++) {
        sprite_liberar(&sprLado[i]);
        sprLadoEhBase[i] = 0;
        lado[i].set = 0;
        memset(&dispLado[i], 0, sizeof(DispPoke));
    }
    setMsg("Selecao limpa. Escolha 2 Pokemon.", COL_GREEN);
    needConfirmExit = 0;
}

static void trocar_lados(void) {
    Lado tmpL;
    Sprite tmpS;
    DispPoke tmpD;
    if (!lado[0].set && !lado[1].set) {
        setMsg("Nada pra trocar. Escolha 2 Pokemon.", COL_RED);
        return;
    }
    tmpL = lado[0]; lado[0] = lado[1]; lado[1] = tmpL;
    tmpS = sprLado[0]; sprLado[0] = sprLado[1]; sprLado[1] = tmpS;
    { int tmpB = sprLadoEhBase[0];
      sprLadoEhBase[0] = sprLadoEhBase[1]; sprLadoEhBase[1] = tmpB; }
    tmpD = dispLado[0]; dispLado[0] = dispLado[1]; dispLado[1] = tmpD;
    setMsg("Lados trocados.", COL_GREEN);
    needConfirmExit = 0;
}

static void alternar_lista(void) {
    char buf[96];
    listMode = listMode ? 0 : 1;
    cursor = 0;
    rebuildView();
    snprintf(buf, sizeof(buf), "Lista: %s (%d)",
             (listMode == 0) ? "Especies" : "Formas", viewCount);
    setMsg(buf, COL_YELLOW);
    needConfirmExit = 0;
}

/* ---------- tela de cima: comparacao A/B ---------- */
/* Cartao de um lado (x=8 ou 206, y=40, 186x86). Se o lado esta
 * vazio, mostra a previa do cursor (moldura amarela). Retorna o
 * DispPoke exibido (NULL se nao ha nada p/ mostrar). */
static const DispPoke *desenharCartao(int n, float x) {
    const DispPoke *d = NULL;
    const Sprite *sp = NULL;
    int previa = 0;
    char buf[96];
    float tx = x + 76.0f;
    float tw = 102.0f;
    if (lado[n].set) {
        d = &dispLado[n];
        sp = &sprLado[n];
    } else if (dispCursorValido && (n == 0 || lado[0].set)) {
        /* Previa so no proximo lado a escolher. */
        d = &dispCursor;
        sp = &spriteGrande;
        previa = 1;
    }
    painel(x, 40.0f, 186.0f, 86.0f, COL_PANEL,
           previa ? COL_YELLOW : (n == 0 ? COL_CYAN : COL_VIOLET));
    if (previa) moldura(x, 40.0f, 186.0f, 86.0f, COL_YELLOW, 2.0f);
    /* Selo do lado, canto superior esquerdo do cartao. */
    C2D_DrawRectSolid(x + 4.0f, 44.0f, 0.65f, 38.0f, 12.0f,
                      previa ? COL_YELLOW : (n == 0 ? COL_CYAN : COL_VIOLET));
    snprintf(buf, sizeof(buf), "LADO %d", n + 1);
    desenharTextoCentro(buf, x + 23.0f, 45.0f, 0.36f, COL_DARKTXT);
    if (d == NULL) {
        desenharTextoCentroFit(n == 0 ? "Escolha na grade" : "Escolha o Lado 1",
                               x + 93.0f, 72.0f, 170.0f, 0.52f, COL_GRAY);
        desenharTextoCentro("de baixo (A confirma)", x + 93.0f, 92.0f, 0.42f, COL_GRAY);
        return NULL;
    }
    C2D_DrawCircleSolid(x + 38.0f, 86.0f, 0.25f, 31.0f, C2D_Color32(42, 25, 82, 255));
    desenharSprite(sp, d->tipo1, x + 38.0f, 86.0f, 60.0f);
    desenharTextoFitEsq(d->nome, tx, 45.0f, tw, 0.56f, COL_WHITE);
    snprintf(buf, sizeof(buf), "#%04d - Gen %d", (int)d->dex, (int)d->gen);
    desenharTexto(buf, tx, 63.0f, 0.42f, COL_CYAN);
    if (d->tipo2 != T_NENHUM)
        snprintf(buf, sizeof(buf), "%s / %s", TIPO_NOMES[d->tipo1], TIPO_NOMES[d->tipo2]);
    else
        snprintf(buf, sizeof(buf), "%s", TIPO_NOMES[d->tipo1]);
    desenharTextoFitEsq(buf, tx, 77.0f, tw, 0.46f, COL_VIOLET);
    if (d->hab2[0] != '\0')
        snprintf(buf, sizeof(buf), "Hab: %s, %s", d->hab1, d->hab2);
    else
        snprintf(buf, sizeof(buf), "Hab: %s", d->hab1);
    desenharTextoFitEsq(buf, tx, 92.0f, tw, 0.38f, COL_GRAY);
    if (previa) {
        desenharTextoFitEsq("A: escolher", tx, 106.0f, tw, 0.44f, COL_GREEN);
    } else {
        if (d->golpes[1][0] != '\0')
            snprintf(buf, sizeof(buf), "%s, %s", d->golpes[0], d->golpes[1]);
        else
            snprintf(buf, sizeof(buf), "%s", d->golpes[0]);
        desenharTextoFitEsq(buf, tx, 106.0f, tw, 0.38f, COL_GRAY);
    }
    return d;
}

/* Painel de stats: 6 stats + total + STAB. Vencedor em verde,
 * empate em amarelo, perdedor em cinza. A previa entra na conta
 * (para decidir), indicada pela moldura amarela do cartao. */
static void desenharStats(const DispPoke *esq, const DispPoke *dir) {
    static const char *rot[6] = {"HP", "ATQ", "DEF", "SPA", "SPD", "VEL"};
    u8 sE[6], sD[6];
    int i;
    char buf[128];
    painel(8.0f, 132.0f, 384.0f, 84.0f, COL_PANEL, COL_LINE);
    if (esq != NULL) {
        sE[0] = esq->hp; sE[1] = esq->atk; sE[2] = esq->def;
        sE[3] = esq->spa; sE[4] = esq->spd; sE[5] = esq->spe;
    } else {
        for (i = 0; i < 6; i++) sE[i] = 0;
    }
    if (dir != NULL) {
        sD[0] = dir->hp; sD[1] = dir->atk; sD[2] = dir->def;
        sD[3] = dir->spa; sD[4] = dir->spd; sD[5] = dir->spe;
    } else {
        for (i = 0; i < 6; i++) sD[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        float y = 135.0f + (float)i * 10.0f;
        int ambos = (esq != NULL && dir != NULL);
        u32 corE = COL_WHITE, corD = COL_WHITE;
        u32 barE = COL_CYAN, barD = COL_VIOLET;
        if (ambos) {
            if (sE[i] > sD[i]) { corE = COL_GREEN; barE = COL_GREEN; barD = COL_BARLOSE; }
            else if (sD[i] > sE[i]) { corD = COL_GREEN; barD = COL_GREEN; barE = COL_BARLOSE; }
            else { corE = COL_YELLOW; corD = COL_YELLOW; barE = COL_YELLOW; barD = COL_YELLOW; }
        }
        desenharTextoCentro(rot[i], 200.0f, y, 0.38f, COL_GRAY);
        if (esq != NULL) {
            snprintf(buf, sizeof(buf), "%d", (int)sE[i]);
            desenharTextoDireita(buf, 58.0f, y, 0.40f, corE);
            C2D_DrawRectSolid(64.0f, y + 3.0f, 0.3f, 104.0f, 6.0f, COL_BARBG);
            C2D_DrawRectSolid(64.0f, y + 3.0f, 0.35f,
                              104.0f * (float)sE[i] / 255.0f, 6.0f, barE);
        }
        if (dir != NULL) {
            snprintf(buf, sizeof(buf), "%d", (int)sD[i]);
            desenharTexto(buf, 342.0f, y, 0.40f, corD);
            C2D_DrawRectSolid(232.0f, y + 3.0f, 0.3f, 104.0f, 6.0f, COL_BARBG);
            C2D_DrawRectSolid(232.0f, y + 3.0f, 0.35f,
                              104.0f * (float)sD[i] / 255.0f, 6.0f, barD);
        }
    }
    /* Total. */
    {
        float y = 135.0f + 6.0f * 10.0f;
        int tE = (esq != NULL) ? disp_total(esq) : 0;
        int tD = (dir != NULL) ? disp_total(dir) : 0;
        u32 corE = COL_WHITE, corD = COL_WHITE;
        if (esq != NULL && dir != NULL) {
            if (tE > tD) corE = COL_GREEN;
            else if (tD > tE) corD = COL_GREEN;
            else { corE = COL_YELLOW; corD = COL_YELLOW; }
        }
        desenharTextoCentro("TOTAL", 200.0f, y, 0.38f, COL_YELLOW);
        if (esq != NULL) {
            snprintf(buf, sizeof(buf), "%d", tE);
            desenharTextoDireita(buf, 168.0f, y - 1.0f, 0.46f, corE);
        }
        if (dir != NULL) {
            snprintf(buf, sizeof(buf), "%d", tD);
            desenharTexto(buf, 232.0f, y - 1.0f, 0.46f, corD);
        }
    }
    /* Vantagem de tipo: melhor STAB de cada lado. */
    {
        float y = 135.0f + 7.0f * 10.0f;
        if (esq != NULL && dir != NULL) {
            u8 t1, m1, t2, m2;
            melhor_stab(esq, dir, &t1, &m1);
            melhor_stab(dir, esq, &t2, &m2);
            snprintf(buf, sizeof(buf), "STAB: %s %s  x  %s %s",
                     TIPO_NOMES[t1], mult_texto(m1), TIPO_NOMES[t2], mult_texto(m2));
            desenharTextoCentroFit(buf, 200.0f, y, 368.0f, 0.42f, COL_YELLOW);
        } else {
            desenharTextoCentro("Escolha 2 Pokemon na grade de baixo.",
                                200.0f, y, 0.42f, COL_CYAN);
        }
    }
}

static void desenharComparacaoTopo(void) {
    char sub[64];
    const DispPoke *esq, *dir;
    if (listMode == 1 && filterLetter)
        snprintf(sub, sizeof(sub), "Formas | Filtro: %c", filterLetter);
    else if (listMode == 1)
        snprintf(sub, sizeof(sub), "Formas (%d)", viewCount);
    else if (filterLetter)
        snprintf(sub, sizeof(sub), "Filtro: %c (%d)", filterLetter, viewCount);
    else
        snprintf(sub, sizeof(sub), "Nacional 1-1025");
    cabecalho(400.0f, "Pokemon Comparator", sub);
    esq = desenharCartao(0, 8.0f);
    dir = desenharCartao(1, 206.0f);
    /* VS no meio dos cartoes. */
    C2D_DrawCircleSolid(200.0f, 83.0f, 0.7f, 13.0f, COL_PURPLE);
    desenharTextoCentro("VS", 200.0f, 76.0f, 0.48f, COL_WHITE);
    desenharStats(esq, dir);
    if (msg[0] != '\0') rodape(400.0f, msg, msgColor);
    else rodape(400.0f, "A: escolher/detalhes   L/R: pagina   Y: letra   X: limpar",
                COL_GRAY);
}

/* ---------- tela de baixo: grade de toque 6x5 ---------- */
static void desenharGradeBaixo(void) {
    char buf[96];
    int i;
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, 320.0f, 24.0f, C2D_Color32(13, 8, 31, 245));
    C2D_DrawRectSolid(0.0f, 24.0f, 0.15f, 320.0f, 2.0f, COL_PURPLE);
    if (dispCursorValido) {
        snprintf(buf, sizeof(buf), "#%04d %s", (int)dispCursor.dex, dispCursor.nome);
        desenharTextoFitEsq(buf, 8.0f, 3.0f, 190.0f, 0.55f, COL_WHITE);
    } else {
        desenharTexto("Nada com essa letra", 8.0f, 3.0f, 0.55f, COL_YELLOW);
    }
    snprintf(buf, sizeof(buf), "Pag %d/%d - %d", paginaAtual() + 1,
             totalPaginas(), viewCount);
    desenharTextoDireita(buf, 312.0f, 5.0f, 0.45f, COL_GRAY);
    /* Fundos das celulas primeiro (o sprite pode transbordar). */
    for (i = 0; i < GRID_PER_PAGE; i++) {
        float x, y;
        retCelula(i, &x, &y);
        painel(x, y, GRADE_CELL_W, GRADE_CELL_H, COL_PANEL2, COL_LINE);
    }
    for (i = 0; i < GRID_PER_PAGE; i++) {
        int pos = paginaAtual() * GRID_PER_PAGE + i;
        float x, y;
        int idx, s;
        if (pos >= viewCount) break;
        idx = viewIdx[pos];
        retCelula(i, &x, &y);
        desenharSprite(spriteDaGrade(pos), tipo_da_entrada(listMode, idx),
                       x + GRADE_CELL_W / 2.0f, y + GRADE_CELL_H / 2.0f - 2.0f,
                       GRADE_SPRITE_TAM);
        /* Numero sobre selo escuro, canto inferior da celula. */
        C2D_DrawRectSolid(x + 2.0f, y + GRADE_CELL_H - 12.0f, 0.65f,
                          31.0f, 10.0f, C2D_Color32(7, 5, 18, 200));
        snprintf(buf, sizeof(buf), "%03d", (int)dex_da_entrada(listMode, idx));
        desenharTextoCentro(buf, x + 17.5f, y + GRADE_CELL_H - 11.0f, 0.36f, COL_GRAY);
        /* Selo do lado ja escolhido (1 verde, 2 roxo) — sem vermelho:
         * este app nao injeta, entao nada de contorno de bloqueio. */
        for (s = 0; s < 2; s++) {
            if (lado[s].set && lado[s].isForma == listMode && lado[s].idx == idx) {
                C2D_DrawRectSolid(x + GRADE_CELL_W - 15.0f, y + 2.0f, 0.65f,
                                  13.0f, 11.0f, (s == 0) ? COL_GREEN : COL_VIOLET);
                desenharTextoCentro((s == 0) ? "1" : "2",
                                    x + GRADE_CELL_W - 8.5f, y + 2.0f, 0.38f, COL_DARKTXT);
            }
        }
        if (pos == cursor) {
            moldura(x - 2.0f, y - 2.0f, GRADE_CELL_W + 4.0f,
                    GRADE_CELL_H + 4.0f, COL_CYAN, 3.0f);
            moldura(x, y, GRADE_CELL_W, GRADE_CELL_H, COL_YELLOW, 1.0f);
        }
    }
    /* Barrinha lateral: trilho + cursor proporcional a pagina. */
    painel(BARRA_X, BARRA_Y, BARRA_W, BARRA_H, COL_PANEL, COL_LINE);
    {
        int paginas = totalPaginas();
        float cursorH, cursorY;
        if (paginas <= 1 || viewCount <= 0) {
            cursorH = BARRA_H - 4.0f;
            cursorY = BARRA_Y + 2.0f;
        } else {
            cursorH = BARRA_H * (float)GRID_PER_PAGE / (float)viewCount;
            if (cursorH < 20.0f) cursorH = 20.0f;
            if (cursorH > BARRA_H - 4.0f) cursorH = BARRA_H - 4.0f;
            cursorY = BARRA_Y + (BARRA_H - cursorH) *
                      (float)paginaAtual() / (float)(paginas - 1);
        }
        C2D_DrawRectSolid(BARRA_X + 2.0f, cursorY, 0.5f,
                          BARRA_W - 4.0f, cursorH,
                          (paginas <= 1) ? COL_LINE : COL_PURPLE);
        moldura(BARRA_X + 2.0f, cursorY, BARRA_W - 4.0f, cursorH, COL_CYAN, 1.0f);
    }
    {
        static const char *rotulos[4] = {"Buscar", "Formas", "Limpar", "Ajuda"};
        for (i = 0; i < 4; i++) {
            float x, y, w, h;
            const char *rot = rotulos[i];
            int ativo = 0;
            if (i == 0) ativo = (filterLetter != 0);
            if (i == 1) {
                rot = (listMode == 1) ? "Especies" : "Formas";
                ativo = (listMode == 1);
            }
            retBotaoLista(i, &x, &y, &w, &h);
            botao(x, y, w, h, rot, ativo);
        }
    }
}

/* ---------- seletor de letra / ajuda / confirmar saida ---------- */
static void desenharPickerBaixo(void) {
    char buf[64];
    int i;
    static const char *rotulos[4] = {"<", ">", "Aplicar", "Limpar"};
    C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 320.0f, 240.0f, C2D_Color32(0, 0, 0, 170));
    uiPainelZ = 0.90f; uiTextoZ = 0.95f;
    painel(30.0f, 44.0f, 260.0f, 142.0f, COL_PANEL, COL_CYAN);
    desenharTextoCentro("Buscar por letra", 160.0f, 52.0f, 0.60f, COL_YELLOW);
    snprintf(buf, sizeof(buf), "%c", pickLetter);
    desenharTextoCentro(buf, 160.0f, 78.0f, 1.30f, COL_WHITE);
    desenharTextoCentro("Cima/Baixo ou L/R muda a letra", 160.0f, 124.0f, 0.42f, COL_GRAY);
    for (i = 0; i < 4; i++) {
        float x, y, w, h;
        retBotaoLetra(i, &x, &y, &w, &h);
        botao(x, y, w, h, rotulos[i], i == 2);
    }
    uiPainelZ = 0.2f; uiTextoZ = 0.75f;
}

static void desenharAjuda(int telaBaixo) {
    static const char *linhasGrade[] = {
        "D-pad/Circle Pad: mover na grade",
        "A: escolher Lado 1, depois Lado 2",
        "A num ja escolhido: detalhes",
        "Toque: 1o seleciona, 2o confirma",
        "L/R: rolar a grade de pagina",
        "Barrinha lateral: tocar/arrastar",
        "Y: letra  X: limpar  SEL: trocar",
        "B: voltar/sair  START: HOME",
    };
    static const char *linhasDetalhe[] = {
        "D-pad esq/dir: trocar de aba",
        "L/R ou toque: trocar de aba",
        "Info / Habilidades / Golpes",
        "Cima/Baixo: paginas de golpes",
        "B: voltar a comparacao",
        "Comparator e so para comparar:",
        "nao edita save nenhum",
        "A/B/toque: fechar esta ajuda",
    };
    const char **linhas = (detalhe >= 0) ? linhasDetalhe : linhasGrade;
    float largura = telaBaixo ? 320.0f : 400.0f;
    float x = telaBaixo ? 16.0f : 56.0f;
    float w = largura - x * 2.0f;
    int i;
    C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, largura, 240.0f, C2D_Color32(0, 0, 0, 170));
    uiPainelZ = 0.90f; uiTextoZ = 0.95f;
    painel(x, 30.0f, w, 180.0f, COL_PANEL, COL_CYAN);
    desenharTextoCentro("Ajuda", largura / 2.0f, 40.0f, 0.66f, COL_YELLOW);
    for (i = 0; i < 8; i++) {
        desenharTextoCentroFit(linhas[i], largura / 2.0f,
                               68.0f + (float)i * 16.0f, w - 16.0f, 0.48f,
                               (i == 7) ? COL_GRAY : COL_WHITE);
    }
    uiPainelZ = 0.2f; uiTextoZ = 0.75f;
}

static void desenharConfirmarSaida(void) {
    C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 320.0f, 240.0f, C2D_Color32(0, 0, 0, 170));
    uiPainelZ = 0.90f; uiTextoZ = 0.95f;
    painel(40.0f, 78.0f, 240.0f, 84.0f, COL_PANEL, COL_RED);
    desenharTextoCentro("Sair do Comparator?", 160.0f, 92.0f, 0.62f, COL_WHITE);
    desenharTextoCentro("B de novo: sair", 160.0f, 122.0f, 0.52f, COL_RED);
    desenharTextoCentro("A: continuar", 160.0f, 142.0f, 0.52f, COL_GREEN);
    uiPainelZ = 0.2f; uiTextoZ = 0.75f;
}

/* ---------- pagina de detalhes ---------- */
#define DET_STEP 13
/* Escreve `texto` quebrado em linhas de ate `maxChars` (quebra em
 * espacos), a partir de (x, y). Retorna a proxima y livre. */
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
            desenharTexto(linha, x, y, 0.46f, cor);
            y += (float)DET_STEP;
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
        desenharTexto(linha, x, y, 0.46f, cor);
        y += (float)DET_STEP;
    }
    return y;
}

/* Quebra `texto` em linhas que cabem em `maxW` (mede com a fonte
 * de verdade), avancando `passo` por linha. Retorna a proxima y. */
static float escrever_quebrado_largura(const char *texto, float x, float y,
                                       float maxW, float escala, float passo,
                                       u32 cor) {
    char linha[160];
    int li = 0;
    const char *p = texto;
    if (texto == NULL) return y;
    while (*p != '\0') {
        const char *w;
        int wl;
        char teste[160];
        while (*p == ' ') p++;
        if (*p == '\0') break;
        w = p;
        while (*p != '\0' && *p != ' ') p++;
        wl = (int)(p - w);
        if (li > 0) {
            snprintf(teste, sizeof(teste), "%s %.*s", linha, wl, w);
            if (larguraTexto(teste, escala) > maxW) {
                desenharTexto(linha, x, y, escala, cor);
                y += passo;
                li = 0;
            }
        }
        if (li > 0) linha[li++] = ' ';
        if (li + wl >= (int)sizeof(linha)) wl = (int)sizeof(linha) - li - 1;
        if (wl > 0) {
            memcpy(linha + li, w, (size_t)wl);
            li += wl;
            linha[li] = '\0';
        }
    }
    if (li > 0) {
        desenharTexto(linha, x, y, escala, cor);
        y += passo;
    }
    return y;
}

/* Lista os tipos atacantes cujo multiplicador contra (def1, def2)
 * esta entre minMult e maxMult (em quartos). */
static void listar_mult(char *dst, int dstSize, u8 def1, u8 def2,
                        int minMult, int maxMult, int comValor) {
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

static float desenhar_habilidade(const char *rotulo, const char *nome, float y) {
    char buf[160];
    const char *desc;
    if (nome == NULL || nome[0] == '\0') return y;
    snprintf(buf, sizeof(buf), "%s: %s", rotulo, nome);
    desenharTexto(buf, 24.0f, y, 0.52f, COL_YELLOW);
    desc = hab_descricao(nome);
    if (desc[0] != '\0') {
        y = escrever_quebrado(desc, 24.0f, y + 16.0f, 62, COL_WHITE);
    } else {
        y += 16.0f;
    }
    return y + 8.0f;
}

static void desenharDetalheTopo(void) {
    int n = detalhe;
    const DispPoke *d = &dispLado[n];
    const GuiaResumo *g = &GUIA_RESUMO[d->dex];
    char titulo[64], buf[256], buf2[192];
    static const char *abaNome[3] = {"Info", "Habilidades", "Golpes"};
    float y;
    snprintf(titulo, sizeof(titulo), "#%04d  %s", (int)d->dex, d->nome);
    snprintf(buf, sizeof(buf), "Detalhes - %s", abaNome[detalhePag]);
    cabecalho(400.0f, titulo, buf);

    if (detalhePag == 0) {
        /* --- Info --- */
        painel(10.0f, 44.0f, 132.0f, 96.0f, COL_PANEL, COL_PURPLE);
        C2D_DrawCircleSolid(76.0f, 88.0f, 0.25f, 36.0f, C2D_Color32(42, 25, 82, 255));
        desenharSprite(&sprLado[n], d->tipo1, 76.0f, 88.0f, 68.0f);
        if (lado[n].isForma && sprLadoEhBase[n])
            desenharTextoCentro("(sprite da especie base)", 76.0f, 126.0f, 0.34f, COL_GRAY);
        painel(152.0f, 44.0f, 238.0f, 96.0f, COL_PANEL, COL_LINE);
        {
            float x = 166.0f;
            x += pilulaTipo(x, 52.0f, d->tipo1) + 5.0f;
            if (d->tipo2 != T_NENHUM) pilulaTipo(x, 52.0f, d->tipo2);
        }
        if (d->altura_dm > 0)
            snprintf(buf, sizeof(buf), "Altura: %d.%d m    Peso: %d.%d kg",
                     (int)(d->altura_dm / 10), (int)(d->altura_dm % 10),
                     (int)(d->peso_hg / 10), (int)(d->peso_hg % 10));
        else
            snprintf(buf, sizeof(buf), "Altura: -    Peso: -");
        desenharTexto(buf, 166.0f, 74.0f, 0.48f, COL_WHITE);
        snprintf(buf, sizeof(buf), "Geracao %d    Total (BST): %d",
                 (int)d->gen, disp_total(d));
        desenharTexto(buf, 166.0f, 89.0f, 0.48f, COL_WHITE);
        if (g->nature[0] != '\0') {
            snprintf(buf, sizeof(buf), "Sugestao: Nature %s", g->nature);
            desenharTextoFitEsq(buf, 166.0f, 104.0f, 212.0f, 0.46f, COL_CYAN);
            snprintf(buf, sizeof(buf), "Item: %s%s", g->item,
                     g->sugestao ? " (SUGESTAO)" : " (consagrado)");
            desenharTextoFitEsq(buf, 166.0f, 118.0f, 212.0f, 0.46f, COL_CYAN);
        } else {
            desenharTexto("Sugestao: -", 166.0f, 104.0f, 0.46f, COL_CYAN);
        }
        painel(10.0f, 146.0f, 380.0f, 68.0f, COL_PANEL, COL_LINE);
        snprintf(buf, sizeof(buf), "Evolucao: %s", g->evol);
        y = escrever_quebrado_largura(buf, 20.0f, 149.0f, 360.0f,
                                      0.36f, 12.0f, COL_WHITE);
        if (y < 173.0f) y = 173.0f; /* fraco/resiste sempre no mesmo lugar */
        listar_mult(buf2, sizeof(buf2), d->tipo1, d->tipo2, 8, 16, 1);
        snprintf(buf, sizeof(buf), "Fraco: %s", buf2);
        desenharTextoFitEsq(buf, 20.0f, y, 360.0f, 0.42f, COL_RED);
        listar_mult(buf2, sizeof(buf2), d->tipo1, d->tipo2, 1, 2, 1);
        snprintf(buf, sizeof(buf), "Resiste: %s", buf2);
        desenharTextoFitEsq(buf, 20.0f, y + 14.0f, 250.0f, 0.42f, COL_GREEN);
        listar_mult(buf2, sizeof(buf2), d->tipo1, d->tipo2, 0, 0, 0);
        snprintf(buf, sizeof(buf), "Imune: %s", buf2);
        desenharTextoFitEsq(buf, 276.0f, y + 14.0f, 104.0f, 0.42f, COL_GRAY);
    } else if (detalhePag == 1) {
        /* --- Habilidades com descricao em pt-BR --- */
        painel(10.0f, 44.0f, 380.0f, 168.0f, COL_PANEL, COL_LINE);
        y = 54.0f;
        y = desenhar_habilidade("Hab 1", d->hab1, y);
        y = desenhar_habilidade("Hab 2", d->hab2, y);
        y = desenhar_habilidade("Oculta", d->habH, y);
        if (d->hab2[0] == '\0' && d->habH[0] == '\0') {
            desenharTexto("(so uma habilidade)", 24.0f, y, 0.46f, COL_GRAY);
        }
    } else {
        /* --- Golpes (learnset completo, 16 por pagina) --- */
        u32 ini = LEARN_OFFSET[d->dex];
        u32 fim = LEARN_OFFSET[d->dex + 1];
        u32 totalGolpes = fim - ini;
        int paginas = (int)((totalGolpes + DET_MOVE_PER_PAGE - 1) / DET_MOVE_PER_PAGE);
        int i;
        if (paginas < 1) paginas = 1;
        if (detalheMovePage >= paginas) detalheMovePage = paginas - 1;
        if (detalheMovePage < 0) detalheMovePage = 0;
        painel(10.0f, 44.0f, 380.0f, 168.0f, COL_PANEL, COL_LINE);
        snprintf(buf, sizeof(buf), "Todos os golpes (%d) - pag %d/%d",
                 (int)totalGolpes, detalheMovePage + 1, paginas);
        desenharTexto(buf, 24.0f, 52.0f, 0.50f, COL_YELLOW);
        for (i = 0; i < DET_MOVE_PER_PAGE; i++) {
            u32 k = ini + (u32)(detalheMovePage * DET_MOVE_PER_PAGE + i);
            const char *nomeGolpe;
            float x, yy;
            if (k >= fim) break;
            nomeGolpe = NOME_GOLPE[LEARN_MOVES[k]];
            x = 24.0f + (float)(i % DET_MOVE_COLS) * 188.0f;
            yy = 78.0f + (float)(i / DET_MOVE_COLS) * 16.0f;
            desenharTextoFitEsq(nomeGolpe ? nomeGolpe : "?", x, yy, 180.0f, 0.48f, COL_WHITE);
        }
        desenharTextoCentro("Cima/Baixo: paginas de golpes", 200.0f, 196.0f, 0.42f, COL_GRAY);
    }
    rodape(400.0f, "L/R ou D-pad esq/dir: aba   B: voltar", COL_GRAY);
}

static void desenharDetalheBaixo(void) {
    char buf[96];
    int i;
    static const char *rotulos[4] = {"Info", "Habilidades", "Golpes", "Voltar"};
    C2D_DrawRectSolid(0.0f, 0.0f, 0.15f, 320.0f, 34.0f, C2D_Color32(13, 8, 31, 245));
    C2D_DrawRectSolid(0.0f, 34.0f, 0.15f, 320.0f, 2.0f, COL_PURPLE);
    snprintf(buf, sizeof(buf), "Detalhes: %s", dispLado[detalhe].nome);
    desenharTextoFitEsq(buf, 10.0f, 7.0f, 220.0f, 0.56f, COL_WHITE);
    snprintf(buf, sizeof(buf), "Lado %d", detalhe + 1);
    desenharTextoDireita(buf, 310.0f, 10.0f, 0.45f, COL_GRAY);
    for (i = 0; i < 4; i++) {
        float x, y, w, h;
        retAbaDetalhe(i, &x, &y, &w, &h);
        botao(x, y, w, h, rotulos[i], i == detalhePag);
    }
    painel(8.0f, 76.0f, 304.0f, 96.0f, COL_PANEL, COL_LINE);
    snprintf(buf, sizeof(buf), "Lado 1: %s", lado[0].set ? dispLado[0].nome : "---");
    desenharTextoFitEsq(buf, 20.0f, 86.0f, 280.0f, 0.50f, COL_CYAN);
    snprintf(buf, sizeof(buf), "Lado 2: %s", lado[1].set ? dispLado[1].nome : "---");
    desenharTextoFitEsq(buf, 20.0f, 106.0f, 280.0f, 0.50f, COL_VIOLET);
    desenharTexto("Toque nas abas ou use L/R.", 20.0f, 132.0f, 0.46f, COL_WHITE);
    desenharTexto("Cima/Baixo passa os golpes.", 20.0f, 150.0f, 0.46f, COL_GRAY);
    botao(86.0f, 186.0f, 148.0f, 28.0f, "Voltar (B)", 0);
}


/* Logo Team Darkness Metal (2026-12-29): splash de abertura, antes da
 * interface e da BGM. A imagem 400x240 e o ULTIMO item do atlas
 * (gfx/sprites.t3s), pra nao deslocar os indices que ja existiam.
 * Fica ~2,4 s (144 quadros a 60 fps) na tela de cima inteira, sem
 * corte, com a tela de baixo preta; botao/toque nao pula.
 * Retorna 1 pra abrir o app e 0 se o aptMainLoop() pediu pra sair
 * (HOME/fechar durante a logo): nesse caso o main vai direto pra
 * limpeza e sai limpo, sem travar. Se a logo nao carregar
 * (logoOk == 0), retorna 1 na hora: falha da logo nunca impede o
 * app de abrir. Efeito: fade-in/out, zoom sutil centrado ate 100%
 * (sem cortar) e leve pulso de brilho, junto do riff. */
static int mostrarLogoTeam(void) {
    int quadro;
    /* Etapa 1 da intro da desenvolvedora (2026-12-30): texto
     * "Team Darkness Metal Apresenta" por 90 quadros (1,5 s),
     * fade de entrada/saida, fundo preto (sem branco), ANTES
     * da logo com o riff (etapa 2, logo abaixo). NAO pulavel:
     * botao/toque e consumido e ignorado (nao vaza pra UI);
     * so o HOME do sistema fecha: aptMainLoop falso devolve o
     * retorno de saida e o main vai pra limpeza, sem UI/BGM. */
    if (topTarget != NULL && botTarget != NULL) {
        int qa;
        for (qa = 0; qa < LOGO_APRESENTA_QUADROS; qa++) {
            int alfa;
            if (!aptMainLoop()) return 0; /* HOME */
            hidScanInput();
            (void)hidKeysDown(); /* consome: nao pula */
            alfa = logo_apresenta_alfa(qa);
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(topTarget);
            desenharTextoCentroFit("Team Darkness Metal", 200.0f, 96.0f, 380.0f, 0.70f, COL_WHITE);
            desenharTextoCentro("Apresenta", 200.0f, 132.0f, 0.52f, COL_PURPLE);
            if (alfa > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.99f, 400.0f, 240.0f,
                                  C2D_Color32(0, 0, 0, (u8)alfa));
            C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
            C2D_SceneBegin(botTarget);
            C3D_FrameEnd(0);
        }
    }
    if (logoOk == 0 || topTarget == NULL || botTarget == NULL) return 1;
    logo_som_tocar(); /* riff junto da logo, antes da UI/BGM */
    for (quadro = 0; quadro < 144; quadro++) {
        if (!aptMainLoop()) { logo_som_parar(); return 0; }
        hidScanInput();
        (void)hidKeysDown(); /* nao pulavel: consome o botao */
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(topTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(topTarget);
        {
            float escala = logo_efeito_escala(quadro);
            int alfa = logo_efeito_alfa(quadro);
            int brilho = logo_efeito_brilho(quadro);
            C2D_DrawImageAt(imgLogo, (400.0f - 400.0f * escala) / 2.0f,
                            (240.0f - 240.0f * escala) / 2.0f, 0.0f, NULL,
                            escala, escala);
            if (brilho > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.85f, 400.0f, 240.0f,
                                  C2D_Color32(255, 255, 255, (u8)brilho));
            if (alfa > 0)
                C2D_DrawRectSolid(0.0f, 0.0f, 0.9f, 400.0f, 240.0f,
                                  C2D_Color32(0, 0, 0, (u8)alfa));
        }
        C2D_TargetClear(botTarget, C2D_Color32(0, 0, 0, 255));
        C2D_SceneBegin(botTarget);
        C3D_FrameEnd(0);
    }
    logo_som_parar(); /* fim/HOME corta o riff antes da BGM */
    return 1;
}

/* ---------- desenho geral ---------- */
static void drawUI(void) {
    /* Sprites antes do frame: cache da grade + previa do cursor.
     * Nao decodifica nada se nada mudou. */
    if (detalhe < 0) {
        carregarPaginaGrade();
        garantirCursor();
    }
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(topTarget, COL_BG);
    C2D_SceneBegin(topTarget);
    desenharFundo(imgTop, 400.0f);
    if (detalhe >= 0) desenharDetalheTopo();
    else desenharComparacaoTopo();
    if (ajudaFixa) desenharAjuda(0);

    C2D_TargetClear(botTarget, COL_BG);
    C2D_SceneBegin(botTarget);
    desenharFundo(imgBot, 320.0f);
    if (detalhe >= 0) desenharDetalheBaixo();
    else desenharGradeBaixo();
    if (picker) desenharPickerBaixo();
    if (needConfirmExit && detalhe < 0 && !picker) desenharConfirmarSaida();
    if (ajudaFixa) desenharAjuda(1);
    C3D_FrameEnd(0);
}

/* ---------- toque ---------- */
static int toqueEm(int px, int py, float x, float y, float w, float h) {
    return px >= (int)x && px < (int)(x + w) && py >= (int)y && py < (int)(y + h);
}

static void aplicarLetra(void) {
    char buf[96];
    filterLetter = pickLetter;
    picker = 0;
    cursor = 0;
    rebuildView();
    snprintf(buf, sizeof(buf), "Filtro: %c (%d)", filterLetter, viewCount);
    setMsg(buf, COL_YELLOW);
    needConfirmExit = 0;
}
static void limparLetra(void) {
    filterLetter = 0;
    picker = 0;
    cursor = 0;
    rebuildView();
    setMsg("Filtro limpo.", COL_GREEN);
    needConfirmExit = 0;
}

/* Toque/arrasto na barrinha: a altura escolhe a pagina da grade. */
static int tocarBarraRolagem(int px, int py) {
    int pagina;
    if (viewCount <= GRID_PER_PAGE) return 0;
    if (px < (int)(BARRA_X - 2.0f)) return 0;
    if (py < (int)(BARRA_Y - 2.0f) ||
        py >= (int)(BARRA_Y + BARRA_H + 2.0f)) return 0;
    pagina = (int)((float)(py - (int)BARRA_Y) * (float)totalPaginas() / BARRA_H);
    rolarParaPagina(pagina);
    needConfirmExit = 0;
    return 1;
}

/* Trata um toque na tela de baixo. Retorna 1 se redesenha. */
static int tratarToque(int px, int py) {
    int i;
    if (ajudaFixa) {
        ajudaFixa = 0;
        return 1;
    }
    if (needConfirmExit) return 0; /* dialogo modal: so A/B */
    if (picker) {
        for (i = 0; i < 4; i++) {
            float x, y, w, h;
            retBotaoLetra(i, &x, &y, &w, &h);
            if (!toqueEm(px, py, x, y, w, h)) continue;
            if (i == 0) pickLetter = (pickLetter == 'A') ? 'Z' : (char)(pickLetter - 1);
            else if (i == 1) pickLetter = (pickLetter == 'Z') ? 'A' : (char)(pickLetter + 1);
            else if (i == 2) aplicarLetra();
            else limparLetra();
            return 1;
        }
        return 0;
    }
    if (detalhe >= 0) {
        for (i = 0; i < 4; i++) {
            float x, y, w, h;
            retAbaDetalhe(i, &x, &y, &w, &h);
            if (!toqueEm(px, py, x, y, w, h)) continue;
            if (i == 3) {
                detalhe = -1;
                setMsg("Voltou a comparacao.", COL_GREEN);
            } else {
                detalhePag = i;
                detalheMovePage = 0;
            }
            return 1;
        }
        if (toqueEm(px, py, 86.0f, 186.0f, 148.0f, 28.0f)) {
            detalhe = -1;
            setMsg("Voltou a comparacao.", COL_GREEN);
            return 1;
        }
        return 0;
    }
    if (tocarBarraRolagem(px, py)) return 1;
    for (i = 0; i < 4; i++) {
        float x, y, w, h;
        retBotaoLista(i, &x, &y, &w, &h);
        if (!toqueEm(px, py, x, y, w, h)) continue;
        needConfirmExit = 0;
        if (i == 0) {
            picker = 1;
            pickLetter = filterLetter ? filterLetter : 'A';
        } else if (i == 1) alternar_lista();
        else if (i == 2) limpar_lados();
        else ajudaFixa = 1;
        return 1;
    }
    for (i = 0; i < GRID_PER_PAGE; i++) {
        float x, y;
        int pos = paginaAtual() * GRID_PER_PAGE + i;
        if (pos >= viewCount) break;
        retCelula(i, &x, &y);
        if (toqueEm(px, py, x - 2.0f, y - 2.0f,
                    GRADE_CELL_W + 4.0f, GRADE_CELL_H + 4.0f)) {
            if (pos == cursor) selecionar_atual();
            else selecionarCursor(pos);
            return 1;
        }
    }
    return 0;
}

/* ---------- main ---------- */
int main(int argc, char *argv[]) {
    u32 lastHeld = 0;
    int holdFrames = 0;
    u32 circleDir = 0;
    int circleFrames = 0;
    int i;
    (void)argc; (void)argv;

    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    topTarget = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botTarget = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuf = C2D_TextBufNew(4096);

    /* Backgrounds + logo embutidos (via tex3ds/bin2o), carregados
     * antes da interface e da BGM pra logo abrir o app. Ordem do
     * atlas (gfx/sprites.t3s): 0 = top.png, 1 = bottom.png,
     * 2 = logo_team.png (ultimo, sem deslocar os anteriores).
     * Se falhar, o fundo fica escuro solido (bgOk = 0) e a logo e
     * pulada (logoOk = 0) — o app abre igual. */
    sheet = C2D_SpriteSheetLoadFromMem(sprites_t3x, sprites_t3x_size);
    if (sheet != NULL && C2D_SpriteSheetCount(sheet) >= 2) {
        imgTop = C2D_SpriteSheetGetImage(sheet, 0);
        imgBot = C2D_SpriteSheetGetImage(sheet, 1);
        bgOk = (imgTop.tex != NULL && imgBot.tex != NULL) ? 1 : 0;
        if (C2D_SpriteSheetCount(sheet) > 2) {
            imgLogo = C2D_SpriteSheetGetImage(sheet, 2);
            logoOk = (imgLogo.tex != NULL) ? 1 : 0;
        }
    }

    /* Logo Team Darkness Metal. Se o HOME/fechar pedir pra sair
     * durante a logo, pula interface/BGM e vai pra limpeza. */
    if (mostrarLogoTeam()) {
    /* Romfs embutido (.3dsx/.cia): sprites em romfs:/sprites/ e a
     * musica em romfs:/bgm.wav. Sem romfs, so a sobrescrita
     * opcional do SD funciona e o resto usa o emblema do tipo. */
    romfsOk = (romfsInit() == 0);
    bgm_init(); /* dubstep-metal em loop; sem DSP/arquivo = silencio */

    msgColor = COL_GREEN;
    rebuildView();
    if (romfsOk == 0) {
        setMsg("AVISO: romfs nao montado! Sprites vao usar o emblema.", COL_RED);
    } else {
        setMsg("Escolha 2 Pokemon na grade de baixo.", COL_GREEN);
    }
    drawUI();

    while (aptMainLoop() && !sair) {
        u32 kDown, kHeld, navHeld, dirCircle = 0;
        circlePosition cp;
        int acted = 0;
        hidScanInput();
        kDown = hidKeysDown();
        kHeld = hidKeysHeld();
        /* Repeticao ao segurar o D-pad (navegar a grade/letra/golpes).
         * Nos detalhes, esq/dir nao repete (troca de aba 1x). */
        navHeld = kHeld & (KEY_DUP | KEY_DDOWN | KEY_DLEFT | KEY_DRIGHT);
        if (detalhe >= 0) navHeld &= (KEY_DUP | KEY_DDOWN);
        if (navHeld != 0 && navHeld == lastHeld) {
            holdFrames++;
            if (holdFrames >= 18 && (holdFrames % 5) == 0) kDown |= navHeld;
        } else {
            holdFrames = 0;
        }
        lastHeld = navHeld;
        /* Circle Pad: limiar + repeticao controlada (eixo dominante). */
        hidCircleRead(&cp);
        if (cp.dx > 45 || cp.dx < -45 || cp.dy > 45 || cp.dy < -45) {
            int adx = (cp.dx < 0) ? -cp.dx : cp.dx;
            int ady = (cp.dy < 0) ? -cp.dy : cp.dy;
            if (adx >= ady) dirCircle = (cp.dx > 0) ? KEY_DRIGHT : KEY_DLEFT;
            else dirCircle = (cp.dy > 0) ? KEY_DUP : KEY_DDOWN;
        }
        if (dirCircle != 0 && dirCircle == circleDir) {
            circleFrames++;
            if (circleFrames >= 18 && (circleFrames % 6) == 0) kDown |= dirCircle;
        } else {
            circleFrames = 0;
            if (dirCircle != 0) kDown |= dirCircle;
        }
        circleDir = dirCircle;
        if (detalhe >= 0 && (dirCircle == KEY_DLEFT || dirCircle == KEY_DRIGHT))
            kDown &= ~(KEY_DLEFT | KEY_DRIGHT);

        if (ajudaFixa) {
            if ((kDown & (KEY_A | KEY_B | KEY_TOUCH)) != 0) {
                ajudaFixa = 0;
                acted = 1;
            }
            if (acted) drawUI();
            gspWaitForVBlank();
            svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM: sem desenhar, o vblank retorna na hora e o laco (prioridade 16) sufocava a musica */
            continue;
        }
        if (needConfirmExit && detalhe < 0 && !picker) {
            if ((kDown & KEY_A) != 0) {
                needConfirmExit = 0;
                setMsg("Continuando no Comparator.", COL_GREEN);
                acted = 1;
            } else if ((kDown & KEY_B) != 0) {
                sair = 1;
                acted = 1;
            }
            if (acted) drawUI();
            gspWaitForVBlank();
            svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM: sem desenhar, o vblank retorna na hora e o laco (prioridade 16) sufocava a musica */
            continue;
        }
        if ((kDown & KEY_START) != 0) {
            /* aptJumpToHomeMenu() so vale no .cia instalado: no
             * .3dsx do Homebrew Launcher nao ha titulo pra
             * suspender e o salto pode crashar (mesma familia do
             * crash de START do Editor, 2026-12-15). No HBL, o
             * START sai limpo pelo mesmo caminho do B/B. */
            if (envIsHomebrew()) {
                sair = 1;
            } else {
                setMsg("Indo pro HOME... (feche com X)", COL_YELLOW);
                drawUI();
                aptJumpToHomeMenu();
            }
            acted = 1;
        }
        if ((kDown & KEY_TOUCH) != 0) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tratarToque(tp.px, tp.py)) acted = 1;
        }
        /* Arrastar a barrinha lateral rola a grade junto do dedo. */
        if (detalhe < 0 && !picker && (kHeld & KEY_TOUCH) != 0 &&
            (kDown & KEY_TOUCH) == 0) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tocarBarraRolagem(tp.px, tp.py)) acted = 1;
        }

        if (detalhe >= 0) {
            if ((kDown & KEY_B) != 0) {
                detalhe = -1;
                setMsg("Voltou a comparacao.", COL_GREEN);
                acted = 1;
            }
            if ((kDown & (KEY_L | KEY_DLEFT)) != 0) {
                detalhePag = (detalhePag + 2) % 3;
                detalheMovePage = 0;
                acted = 1;
            }
            if ((kDown & (KEY_R | KEY_DRIGHT | KEY_A)) != 0) {
                detalhePag = (detalhePag + 1) % 3;
                detalheMovePage = 0;
                acted = 1;
            }
            if ((kDown & KEY_DUP) != 0) {
                if (detalhePag == 2 && detalheMovePage > 0) detalheMovePage--;
                acted = 1;
            }
            if ((kDown & KEY_DDOWN) != 0) {
                if (detalhePag == 2) detalheMovePage++;
                acted = 1;
            }
        } else if (picker) {
            if ((kDown & (KEY_DUP | KEY_L)) != 0) {
                pickLetter = (pickLetter == 'A') ? 'Z' : (char)(pickLetter - 1);
                acted = 1;
            }
            if ((kDown & (KEY_DDOWN | KEY_R)) != 0) {
                pickLetter = (pickLetter == 'Z') ? 'A' : (char)(pickLetter + 1);
                acted = 1;
            }
            if ((kDown & KEY_A) != 0) { aplicarLetra(); acted = 1; }
            if ((kDown & KEY_X) != 0) { limparLetra(); acted = 1; }
            if ((kDown & KEY_B) != 0) {
                picker = 0;
                setMsg("Busca por letra cancelada.", COL_GRAY);
                acted = 1;
            }
        } else {
            if ((kDown & KEY_DLEFT) != 0) { selecionarCursor(cursor - 1); acted = 1; }
            if ((kDown & KEY_DRIGHT) != 0) { selecionarCursor(cursor + 1); acted = 1; }
            if ((kDown & KEY_DUP) != 0) { selecionarCursor(cursor - GRID_COLS); acted = 1; }
            if ((kDown & KEY_DDOWN) != 0) { selecionarCursor(cursor + GRID_COLS); acted = 1; }
            if ((kDown & KEY_L) != 0) { rolarGrade(-1); acted = 1; }
            if ((kDown & KEY_R) != 0) { rolarGrade(1); acted = 1; }
            if ((kDown & KEY_A) != 0) { selecionar_atual(); acted = 1; }
            if ((kDown & KEY_X) != 0) { limpar_lados(); acted = 1; }
            if ((kDown & KEY_Y) != 0) {
                picker = 1;
                pickLetter = filterLetter ? filterLetter : 'A';
                acted = 1;
            }
            if ((kDown & KEY_SELECT) != 0) { trocar_lados(); acted = 1; }
            if ((kDown & KEY_B) != 0) {
                if (lado[1].set) {
                    sprite_liberar(&sprLado[1]);
                    sprLadoEhBase[1] = 0;
                    lado[1].set = 0;
                    memset(&dispLado[1], 0, sizeof(DispPoke));
                    setMsg("Lado 2 limpo.", COL_GREEN);
                } else if (lado[0].set) {
                    sprite_liberar(&sprLado[0]);
                    sprLadoEhBase[0] = 0;
                    lado[0].set = 0;
                    memset(&dispLado[0], 0, sizeof(DispPoke));
                    setMsg("Lado 1 limpo.", COL_GREEN);
                } else if (filterLetter) {
                    limparLetra();
                } else {
                    needConfirmExit = 1;
                }
                acted = 1;
            }
        }
        if (acted) drawUI();
        gspWaitForVBlank();
        svcSleepThread(2 * 1000 * 1000LL); /* cede CPU p/ NDSP/BGM: sem desenhar, o vblank retorna na hora e o laco (prioridade 16) sufocava a musica */
    }

    } /* fim do if (mostrarLogoTeam()) */

    /* Saida sem crash (2026-12-22, mesmo defeito/correcao do Editor
     * e do Tomodachi): sincronizar a GPU antes de liberar
     * texturas/sheet/targets — sem isso, sair (B/B, START no HBL ou
     * fechar pelo HOME) podia crashar com a GPU ainda usando a
     * textura liberada. */
    C3D_FrameSync();
    for (i = 0; i < GRADE_MAX_SPRITES; i++) sprite_liberar(&gradeSprites[i]);
    sprite_liberar(&spriteGrande);
    sprite_liberar(&sprLado[0]);
    sprite_liberar(&sprLado[1]);
    if (sheet != NULL) C2D_SpriteSheetFree(sheet);
    if (textBuf != NULL) C2D_TextBufDelete(textBuf);
    bgm_exit(); /* antes do romfsExit: o BGM le romfs:/bgm.wav */
    if (romfsOk) romfsExit();
    C2D_Fini();
    if (topTarget != NULL) { C3D_RenderTargetDelete(topTarget); topTarget = NULL; }
    if (botTarget != NULL) { C3D_RenderTargetDelete(botTarget); botTarget = NULL; }
    C3D_Fini();
    gfxExit();
    return 0;
}
