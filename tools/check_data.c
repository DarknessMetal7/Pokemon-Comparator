/* Harness de dados do Pokémon Comparator (roda no PC com gcc).
 * Inclui as tabelas reais (pokedex.c + dados_extra.c) e confere:
 * contagens (1025 espécies, 297 formas), altura/peso/BST de 10 espécies
 * conferidas à mão, learnsets (todos os golpes), evoluções e sugestões
 * do GUIA_RESUMO, descrições de habilidades e a tabela de tipos.
 * Uso: gcc -I tools/stubs -I source tools/check_data.c -o /tmp/check_data
 *        && /tmp/check_data
 */
#include <stdio.h>
#include <string.h>
#include "data.h"
#include "dados_extra.h"

/* As tabelas vivem nos .c incluídos aqui (como o build do 3DS faz). */
#include "pokedex.c"
#include "dados_extra.c"

static int falhas = 0;
static int checagens = 0;

static void ok(int cond, const char *msg) {
    checagens++;
    if (!cond) {
        falhas++;
        printf("FALHOU: %s\n", msg);
    }
}

static int bst(const PokeInfo *p) {
    return p->hp + p->atk + p->def + p->spa + p->spd + p->spe;
}

static int golpe_id_por_nome(const char *nome) {
    int i;
    for (i = 0; i <= NOME_GOLPE_MAX; i++) {
        if (NOME_GOLPE[i] && strcmp(NOME_GOLPE[i], nome) == 0) return i;
    }
    return -1;
}

static int learnset_tem(u16 dex, const char *golpe) {
    int id = golpe_id_por_nome(golpe);
    u32 k;
    if (id < 0) return 0;
    for (k = LEARN_OFFSET[dex]; k < LEARN_OFFSET[dex + 1]; k++) {
        if (LEARN_MOVES[k] == (u16)id) return 1;
    }
    return 0;
}

static int learnset_ordenado(u16 dex) {
    u32 k;
    for (k = LEARN_OFFSET[dex] + 1; k < LEARN_OFFSET[dex + 1]; k++) {
        const char *a = NOME_GOLPE[LEARN_MOVES[k - 1]];
        const char *b = NOME_GOLPE[LEARN_MOVES[k]];
        if (a && b && strcmp(a, b) > 0) return 0;
    }
    return 1;
}

int main(void) {
    int i;
    u16 dex;
    char msg[160];

    ok(POKEDEX_COUNT == 1025, "POKEDEX_COUNT == 1025");
    ok(POKE_FORMAS_COUNT == 297, "POKE_FORMAS_COUNT == 297");
    ok(LEARN_TOTAL > 40000, "LEARN_TOTAL > 40000");
    ok(NOME_GOLPE_MAX == 919, "NOME_GOLPE_MAX == 919");

    /* 10 espécies conferidas à mão: altura (dm), peso (hg), BST. */
    struct { u16 dex; u16 alt; u16 peso; int bst; const char *golpe; } amostra[] = {
        {1, 7, 69, 318, "Tackle"},
        {6, 17, 905, 534, "Flamethrower"},
        {445, 19, 950, 600, "Earthquake"},
        {658, 15, 400, 530, "Water Shuriken"},
        {778, 2, 7, 476, "Shadow Claw"},
        {810, 3, 50, 310, "Scratch"},
        {815, 14, 330, 530, "Pyro Ball"},
        {887, 30, 500, 600, "Dragon Darts"},
        {906, 4, 41, 310, "Leafage"},
        {1007, 25, 3030, 670, "Collision Course"},
    };
    for (i = 0; i < 10; i++) {
        const PokeInfo *p = pokedex_por_numero(amostra[i].dex);
        snprintf(msg, sizeof(msg), "#%d existe", amostra[i].dex);
        ok(p != NULL, msg);
        if (!p) continue;
        snprintf(msg, sizeof(msg), "#%d altura %d dm", amostra[i].dex, amostra[i].alt);
        ok(ALTURA_DM[amostra[i].dex] == amostra[i].alt, msg);
        snprintf(msg, sizeof(msg), "#%d peso %d hg", amostra[i].dex, amostra[i].peso);
        ok(PESO_HG[amostra[i].dex] == amostra[i].peso, msg);
        snprintf(msg, sizeof(msg), "#%d BST %d", amostra[i].dex, amostra[i].bst);
        ok(bst(p) == amostra[i].bst, msg);
        snprintf(msg, sizeof(msg), "#%d learnset tem %s", amostra[i].dex, amostra[i].golpe);
        ok(learnset_tem(amostra[i].dex, amostra[i].golpe), msg);
        snprintf(msg, sizeof(msg), "#%d learnset ordenado", amostra[i].dex);
        ok(learnset_ordenado(amostra[i].dex), msg);
    }

    /* Casos extremos do learnset. */
    ok(LEARN_OFFSET[132 + 1] - LEARN_OFFSET[132] == 1, "Ditto: so 1 golpe (Transform)");
    ok(learnset_tem(132, "Transform"), "Ditto: learnset tem Transform");
    ok(LEARN_OFFSET[151 + 1] - LEARN_OFFSET[151] > 100, "Mew: mais de 100 golpes");

    /* Todas as espécies: dados completos. */
    for (dex = 1; dex <= 1025; dex++) {
        snprintf(msg, sizeof(msg), "#%d altura>0", dex);
        ok(ALTURA_DM[dex] > 0, msg);
        snprintf(msg, sizeof(msg), "#%d peso>0", dex);
        ok(PESO_HG[dex] > 0, msg);
        snprintf(msg, sizeof(msg), "#%d learnset nao vazio", dex);
        ok(LEARN_OFFSET[dex + 1] > LEARN_OFFSET[dex], msg);
        snprintf(msg, sizeof(msg), "#%d evolucao nao vazia", dex);
        ok(GUIA_RESUMO[dex].evol[0] != '\0', msg);
        snprintf(msg, sizeof(msg), "#%d sugestao tem item", dex);
        ok(GUIA_RESUMO[dex].item[0] != '\0', msg);
        snprintf(msg, sizeof(msg), "#%d sugestao tem nature", dex);
        ok(GUIA_RESUMO[dex].nature[0] != '\0', msg);
    }
    ok(strstr(GUIA_RESUMO[1].evol, "Ivysaur") != NULL, "Bulbasaur evolui para Ivysaur");
    ok(strstr(GUIA_RESUMO[19].evol, "Raticate") != NULL, "Rattata evolui para Raticate");
    ok(strstr(GUIA_RESUMO[133].evol, "Vaporeon") != NULL, "Eevee tem Vaporeon na linha");

    /* Habilidades: descrições em pt-BR. */
    ok(hab_descricao("Overgrow")[0] != '\0', "Overgrow tem descricao");
    ok(strncmp(hab_descricao("Overgrow"), "[?]", 3) != 0, "Overgrow sem [?]");
    ok(hab_descricao("Levitate")[0] != '\0', "Levitate tem descricao");
    ok(hab_descricao("Inexistente")[0] == '\0', "Habilidade inexistente -> vazio");
    {
        int com_interrogacao = 0;
        int total_habs = 0;
        char vistas[286][24];
        int n_vistas = 0;
        for (i = 0; i < 1025; i++) {
            const char *habs[3] = {POKEDEX[i].hab1, POKEDEX[i].hab2, POKEDEX[i].habH};
            int j;
            for (j = 0; j < 3; j++) {
                const char *d;
                int k, ja_vista = 0;
                if (habs[j][0] == '\0') continue;
                total_habs++;
                d = hab_descricao(habs[j]);
                if (d[0] == '\0') {
                    snprintf(msg, sizeof(msg), "habilidade sem descricao: %s", habs[j]);
                    ok(0, msg);
                }
                for (k = 0; k < n_vistas; k++) {
                    if (strcmp(vistas[k], habs[j]) == 0) { ja_vista = 1; break; }
                }
                if (ja_vista) continue;
                snprintf(vistas[n_vistas], sizeof(vistas[0]), "%s", habs[j]);
                n_vistas++;
                if (strncmp(d, "[?]", 3) == 0) com_interrogacao++;
            }
        }
        printf("habilidades verificadas: %d slots, %d unicas, com [?]: %d\n",
               total_habs, n_vistas, com_interrogacao);
        ok(n_vistas == 286, "286 habilidades unicas nas tabelas");
        ok(com_interrogacao == 7, "exatamente 7 descricoes com [?]");
    }

    /* Formas (297, mesma ordem da Pokedex = indice do sprite):
     * primeira, ultima, amostras Mega/Alola/Galar/Hisui e sanidade
     * de todas (dex valido, nome, tipos, stats > 0). */
    ok(POKE_FORMAS[0].dex == 3, "primeira forma: Venusaur Gigantamax (#3)");
    ok(strcmp(POKE_FORMAS[0].nome, "Venusaur Gigantamax") == 0,
       "forma 0 = Venusaur Gigantamax");
    ok(POKE_FORMAS[3].dex == 6 &&
       strcmp(POKE_FORMAS[3].nome, "Charizard Mega X") == 0 &&
       POKE_FORMAS[3].tipo2 == T_DRAGAO && POKE_FORMAS[3].atk == 130,
       "forma 3 = Charizard Mega X (Fogo/Dragao, ATQ 130)");
    ok(strcmp(POKE_FORMAS[15].nome, "Raichu de Alola") == 0,
       "forma 15 = Raichu de Alola");
    ok(strcmp(POKE_FORMAS[25].nome, "Meowth de Galar") == 0,
       "forma 25 = Meowth de Galar");
    ok(strcmp(POKE_FORMAS[28].nome, "Arcanine de Hisui") == 0,
       "forma 28 = Arcanine de Hisui");
    ok(POKE_FORMAS[296].dex == 1024, "ultima forma: Terapagos (#1024)");
    ok(POKE_FORMAS_COUNT == 297, "297 formas");
    for (i = 0; i < POKE_FORMAS_COUNT; i++) {
        const PokeForma *f = &POKE_FORMAS[i];
        snprintf(msg, sizeof(msg), "forma %d dex valido", i);
        ok(f->dex >= 1 && f->dex <= 1025, msg);
        snprintf(msg, sizeof(msg), "forma %d nome/tipos/stats", i);
        ok(f->nome[0] != '\0' && f->tipo1 < NUM_TIPOS &&
           (f->tipo2 < NUM_TIPOS || f->tipo2 == T_NENHUM) &&
           f->hp > 0 && f->atk > 0 && f->def > 0 && f->spa > 0 &&
           f->spd > 0 && f->spe > 0, msg);
    }

    /* Tabela de tipos: sanidade. */
    ok(tipo_mult(T_FOGO, T_GRAMA, T_NENHUM) == 8, "Fogo 2x contra Grama");
    ok(tipo_mult(T_AGUA, T_FOGO, T_NENHUM) == 8, "Agua 2x contra Fogo");
    ok(tipo_mult(T_ELETRICO, T_TERRA, T_NENHUM) == 0, "Eletrico 0x contra Terra");
    ok(tipo_mult(T_NORMAL, T_FANTASMA, T_NENHUM) == 0, "Normal 0x contra Fantasma");
    ok(tipo_mult(T_TERRA, T_ELETRICO, T_VOADOR) == 0, "Terra 0x contra Eletrico/Voador");
    ok(tipo_mult(T_LUTADOR, T_NORMAL, T_PEDRA) == 16, "Lutador 4x contra Normal/Pedra");
    ok(tipo_mult(T_FOGO, T_NORMAL, T_NENHUM) == 4, "Fogo 1x contra Normal");

    printf("checagens: %d, falhas: %d\n", checagens, falhas);
    return falhas ? 1 : 0;
}
