/* BGM em loop via NDSP: carrega romfs:/bgm.wav inteiro (PCM16 mono
 * 22050 Hz, ~1,1 MB) num buffer linear e enfileira UM wavebuf com
 * looping=true — o DSP repete sozinho, sem thread e sem corte no
 * loop. Se qualquer passo falhar, fica em silencio e o app continua
 * igual (nunca quebra a comparacao por causa de som). */
#include <3ds.h> /* ja inclui <3ds/ndsp/ndsp.h> e <3ds/ndsp/channel.h> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bgm.h"

#define BGM_CHN 0
#define BGM_TAXA 22050.0f
#define BGM_ARQUIVO "romfs:/bgm.wav"

static ndspWaveBuf g_wave;
static void *g_buf = NULL;
static int g_started = 0;

static u32 ler_u32le(const u8 *p)
{
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) |
           ((u32)p[3] << 24);
}

static u16 ler_u16le(const u8 *p)
{
    return (u16)((u16)p[0] | ((u16)p[1] << 8));
}

/* Le o WAV e devolve as amostras PCM16 mono 22050 Hz num buffer
 * linear (pronto pro DSP). NULL se o arquivo nao for exatamente
 * esse formato. */
static void *carregar_wav(u32 *out_amostras)
{
    FILE *f = fopen(BGM_ARQUIVO, "rb");
    u8 cab[12];
    void *buf = NULL;
    int fmt_ok = 0;

    if (!f) return NULL;
    if (fread(cab, 1, 12, f) != 12 || memcmp(cab, "RIFF", 4) != 0 ||
        memcmp(cab + 8, "WAVE", 4) != 0) {
        fclose(f);
        return NULL;
    }

    for (;;) {
        u8 ch[8];
        u32 tam;
        long pos;
        if (fread(ch, 1, 8, f) != 8) break;
        tam = ler_u32le(ch + 4);
        pos = ftell(f);
        if (pos < 0) break;

        if (memcmp(ch, "fmt ", 4) == 0 && tam >= 16) {
            u8 fmt[16];
            if (fread(fmt, 1, 16, f) != 16) break;
            /* PCM (1), mono, 22050 Hz, 16 bits — so isso toca. */
            fmt_ok = (ler_u16le(fmt) == 1 && ler_u16le(fmt + 2) == 1 &&
                      ler_u32le(fmt + 4) == 22050 &&
                      ler_u16le(fmt + 14) == 16);
        } else if (memcmp(ch, "data", 4) == 0) {
            if (!fmt_ok || tam < 2) break;
            buf = linearAlloc(tam & ~1u);
            if (!buf) break;
            if (fread(buf, 1, tam & ~1u, f) != (tam & ~1u)) {
                linearFree(buf);
                buf = NULL;
                break;
            }
            *out_amostras = (tam & ~1u) / 2;
            break; /* dados lidos: pronto */
        }
        /* Pula o resto do chunk (chunks tem tamanho par no RIFF). */
        if (fseek(f, pos + (long)tam + (long)(tam & 1), SEEK_SET) != 0)
            break;
    }
    fclose(f);
    return buf;
}

static int dsp_disponivel(void) {
    /* Sem dspfirm.cdc no SD o NDSP pode crashar em titulo instalado
     * (o HBL fornece DSP, por isso no .3dsx funcionava). Sem o
     * arquivo: silencio, app segue normal. */
    FILE *f = fopen("sdmc:/3ds/dspfirm.cdc", "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

void bgm_init(void)
{
    u32 amostras = 0;
    float mix[12] = {0.6f, 0.6f, 0.0f, 0.0f, 0.0f, 0.0f,
                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

    if (g_started) return;
    g_buf = carregar_wav(&amostras);
    if (!g_buf || amostras == 0) return; /* sem BGM: silencioso */
    if (!dsp_disponivel() || ndspInit() != 0) {                /* sem DSP: silencioso */
        linearFree(g_buf);
        g_buf = NULL;
        return;
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(BGM_CHN);
    ndspChnSetInterp(BGM_CHN, NDSP_INTERP_LINEAR);
    ndspChnSetRate(BGM_CHN, BGM_TAXA);
    ndspChnSetFormat(BGM_CHN, NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(BGM_CHN, mix);

    DSP_FlushDataCache(g_buf, amostras * sizeof(s16));
    memset(&g_wave, 0, sizeof(g_wave));
    g_wave.data_vaddr = g_buf;
    g_wave.nsamples = amostras;
    g_wave.looping = true; /* repete pra sempre, sem corte */
    ndspChnWaveBufAdd(BGM_CHN, &g_wave);
    g_started = 1;
}

void bgm_exit(void)
{
    if (!g_started) return;
    g_started = 0;
    ndspChnSetPaused(BGM_CHN, true);
    ndspChnWaveBufClear(BGM_CHN);
    ndspExit();
    if (g_buf) {
        linearFree(g_buf);
        g_buf = NULL;
    }
}
