# Pokémon Comparator para Nintendo 3DS

> Nome anterior: **Comparador de Pokémon** — renomeado para **Pokémon Comparator** em 04/12/2026 (o repositório no GitHub será renomeado na hora do upload).

> **Som da logo (2026-12-29):** a logo Team Darkness Metal entra com fade-in suave, zoom sutil centrado sem cortar, leve pulso de brilho e fade-out; junto dela toca o riff de guitarra metal oficial aprovado pelo Guigo, embutido em 22050 Hz e volume seguro; pular a logo corta o som, a BGM só começa depois e falha de áudio nunca impede o app de abrir. No teste em aparelho, confira efeito e som na logo, corte ao pular/HOME e BGM sem sobreposição.

**por DarknessMetal7**

Escolha **dois Pokémon** na **grade de toque 6×5** da tela de baixo (visual Opção A estilo PKSM, igual ao da Pokédex 3DS edition: sprites grandes e espaçados, barrinha lateral de rolagem) e compare lado a lado na tela de cima: cartão de cada lado com sprite grande, nome, número na Pokédex, tipos, habilidades e golpes principais; abaixo, stats base (HP, Ataque, Defesa, Sp. Atk, Sp. Def, Velocidade) + total e **quem leva vantagem de tipo contra quem** (melhor STAB de cada lado). As barras de stats mostram o **vencedor de cada stat em verde**. O lado ainda vazio mostra a **prévia grande do Pokémon sob o cursor** (moldura amarela), para decidir antes de confirmar. Toca a **música dubstep-metal** em loop (embutida) e o `.cia` tem som de banner próprio.

Aperte **A num Pokémon já escolhido** para abrir a **página de detalhes** dele, com tudo: sprite grande, **altura e peso**, total de stats (BST), **habilidades com a descrição em pt-BR** (a oculta está marcada), **TODOS os golpes** que ele aprende, **cadeia de evoluções**, **fraquezas, resistências e imunidades** de tipo e uma linha de **sugestão** (melhor nature + item segurado).

O app **NÃO edita saves** — só compara. Não há nenhuma função de injeção ou clone.

Repositório: https://github.com/DarknessMetal7/Comparador-de-Pokemon

## Atualização 2026-12-29 — logo Team Darkness Metal + saída sem crash

- **Logo de abertura:** ao abrir, aparece a logo **Team Darkness Metal** (`gfx/logo_team.png`, 400×240) inteira na tela de cima, com a tela de baixo preta, por ~2,4 segundos, antes da interface e da música. Qualquer botão ou toque pula a logo. Se a logo falhar ao carregar, o app abre normalmente, sem ela.
- **Correção do crash ao sair:** a saída agora sincroniza a GPU (`C3D_FrameSync()`) antes de liberar texturas/folha de sprites, o mesmo conserto já aplicado no Editor e no Tomodachi — sair pelo B/B, pelo START (no Homebrew Launcher) ou fechando pelo HOME não deve mais crashar. Apertar HOME durante a logo também sai limpo.
- **Teste no 3DS:** desinstale o `.cia` antigo e instale o novo (não instale por cima). Confira: a logo aparece ao abrir, um botão/toque pula, a música só começa depois da logo, e sair pelo **START** e pelo **HOME** não trava nem crasha.

## Controles

| Botão | Ação |
|---|---|
| D-pad / Circle Pad | Mover o cursor na grade (segurar repete) |
| Toque na grade | 1º toque seleciona, 2º toque no mesmo Pokémon confirma (igual ao A) |
| Toque na barrinha lateral | Rolar a grade (tocar ou arrastar) |
| L / R | Rolar a grade de página (anterior / próxima) |
| A | Escolher para o Lado 1, depois para o Lado 2 (A de novo troca o Lado 2) |
| A (num Pokémon já escolhido) | Abrir a **página de detalhes** dele |
| Botões de toque | **Buscar** (letra) / **Formas** ⇄ **Espécies** (1025 ⇄ 297) / **Limpar** / **Ajuda** |
| Y | Busca por letra (Cima/Baixo ou L/R muda a letra, A aplica, B cancela, X limpa o filtro) |
| X | Limpar a seleção (os dois lados) |
| B | Voltar (cancela a busca, limpa o último lado ou o filtro; sem nada, pede confirmação para sair) |
| SELECT | Trocar os lados |
| START | Minimizar para o HOME Menu (sem fechar; feche com X no HOME) |

### Na página de detalhes

| Botão | Ação |
|---|---|
| L / R, D-pad Esq/Dir ou toque nas abas | Trocar entre **Info** (altura, peso, BST, tipos, evolução, sugestão, efetividade) / **Habilidades** (cada uma com a descrição em pt-BR) / **Golpes** (learnset completo) |
| D-pad Cima/Baixo | Passar as páginas de golpes (16 por página) |
| B (ou toque em Voltar) | Voltar à comparação |

## Como instalar

1. Baixe o artefato da aba **Actions** do repositório (arquivo `PokemonComparator`): ele contém `PokemonComparator.cia`, `.3dsx` e `.smdh`.
2. **.cia (recomendado):** copie o `.cia` para o cartão SD e instale com o **FBI** (SD → CIA → Install). O ícone aparece no HOME Menu.
3. **.3dsx:** copie o `.3dsx` e o `.smdh` para `sdmc:/3ds/PokemonComparator/` e abra pelo Homebrew Launcher.

Requisitos: 3DS com CFW (Luma3DS). Funciona 100% offline.

## Cobertura

- **Todos os 1025 Pokémon** (Gens 1–9) + **297 formas** (regionais de Alola/Galar/Hisui/Paldea, Mega Evoluções, Gigantamax e demais formas alternativas — mesma tabela e mesma ordem da Pokédex 3DS edition), cada uma com **sprite próprio embutido** em 289 delas.
- Espécies/formas de qualquer geração aparecem **iguais às demais, sem contorno vermelho e sem texto de vitrine**: o contorno vermelho é só para os editores de save (Editor/Cloner), onde ele indica que não dá para injetar naquele jogo. Este app não injeta nem clona nada — só compara, então não há o que bloquear.
- A comparação de vantagem de tipo usa a tabela de efetividade da Gen 6+ (inclui o tipo Fada). O multiplicador é exato: 0x, 0.25x, 0.5x, 1x, 2x e 4x.

## Sprites

Os sprites dos 1025 Pokémon + **289 das 297 formas** **vêm EMBUTIDOS no app** (`romfs:/sprites/NNNN.png` e `romfs:/sprites/formas/NNN.png` pelo índice global da forma, PNGs 96x96, fonte PokeAPI/sprites — os mesmos da Pokédex). Faltam só as **8 formas de montaria/modo do Koraidon e do Miraidon** (índices 284–291), sem sprite na fonte: elas mostram o sprite da espécie base, com aviso na página de detalhes — **zero configuração, zero arquivos no SD**. O app carrega do romfs, sob demanda, só o que está na tela: a **página atual da grade** (30 sprites pré-reduzidos a 48px, cache por página, ~480 KB) + os **sprites grandes do cursor e dos 2 lados** (96px, 64 KB cada; ~672 KB no total), porque os 1025 sprites **não cabem na VRAM do 3DS** (só 6 MB) — o app nunca carrega o pacote inteiro. As cores foram corrigidas (o lodepng entrega R,G,B,A e o GPU_RGBA8 espera A,B,G,R; a inversão de bytes `__builtin_bswap32` no upload acabou com os sprites cinza/desbotados). O pacote embutido pesa ~1,6 MB, então o `.cia`/`.3dsx` cresce só ~1,6 MB.

**Sobrescrita opcional no SD:** se você quiser um sprite personalizado para alguma espécie, coloque o PNG em `sdmc:/3ds/PokemonComparator/sprites/NNNN.png` (um PNG por espécie, nomeado pelo número da Pokédex com 4 dígitos — ex.: `0001.png` = Bulbasaur, `0025.png` = Pikachu). O app procura **primeiro no SD e depois no romfs** — o arquivo do SD vence. Para uma forma, o caminho é `sdmc:/3ds/PokemonComparator/sprites/formas/NNN.png` (índice global da forma, 3 dígitos). Sem sprite em nenhum dos dois lugares, o app desenha o **emblema do tipo** e continua com todas as informações em texto — o app funciona 100% sem sprites.

**Como obter sprites personalizados:** use a ferramenta `tools/download_sprites.py` (não baixa nada sozinha — você escolhe os Dex):

```sh
python3 tools/download_sprites.py --dex 1-151        # Kanto (sprites dos jogos, via PokeAPI)
python3 tools/download_sprites.py --dex 1,25,150 --source official   # arte oficial da Pokedex
python3 tools/download_sprites.py --dex all --dest ./sprites         # os 1025 (leva um tempo)
python3 tools/download_sprites.py --check --dest ./sprites           # lista o que falta
```

Depois copie só os PNGs que quiser sobrescrever para o SD: `sdmc:/3ds/PokemonComparator/sprites/`. Fontes: **PokeAPI/sprites** (sprites dos jogos, 96x96, padrão) e **assets.pokemon.com** (arte oficial da Pokédex, 475x475) — as duas citadas no cabeçalho do script. Também dá para usar o pacote de sprites do **PKSM** (os arquivos têm o mesmo formato PNG por número).

**No repositório:** os 1314 PNGs (1025 espécies + 289 formas) **não vão soltos** — vão num zip em `tools/sprites.zip` (estrutura `sprites/NNNN.png` + `sprites/formas/NNN.png`) e são extraídos para `romfs/sprites/` pelo workflow do GitHub Actions **antes** do `make` (ver `.github/workflows/build.yml`, passo "Extrair sprites embutidos p/ romfs", com verificação de contagem = 1025 + 289). O workflow **não usa cache da pasta `tools/`** (o cache restaurava o `sprites.zip` antigo por cima do checkout).

**Detalhe técnico:** o PNG é decodificado com lodepng e reescrito em blocos 8x8 (ordem de Morton), como a GPU do 3DS espera. **Orientação verificada:** o sprite aparece de pé — a escrita e as UVs (`top=1.0`, `bottom=1-h/th`) reproduzem exatamente o layout do conversor tex3ds oficial e do carregador de PNG do Anemone3DS, dois pipelines conhecidos como corretos (ver comentário em `source/sprite.c`). Se mesmo assim aparecer de cabeça para baixo no primeiro teste no 3DS, a correção é trocar `top`/`bottom` em `source/sprite.c` (uma linha só).

## Dados e fontes

- Base: banco de dados do projeto irmão (Pokémon Save Editor), Gens 1–6, estendido para Gens 7, 8 e 9.
- Fontes oficiais: Pokédex oficial (pokemon.com), Pokémon HOME e os dados dos próprios jogos. Quando a Pokédex oficial não retornou dados na pesquisa, os valores foram conferidos em bases públicas de referência (pokemondb.net, Serebii, Smogon, Bulbapedia, Pokémon Showdown).
- **Verificação amostral (10 espécies conferidas individualmente):**
  - 3DS: Bulbasaur 45/49/49/65/65/45 (total 318), Charizard 78/84/78/109/85/100 (534), Garchomp 108/130/95/80/85/102 (600), Greninja 72/95/67/103/71/122 (530), Mimikyu 55/90/80/50/105/96 (476).
  - Vitrine: Grookey 50/65/50/40/40/65 (310), Cinderace 80/116/75/65/75/119 (530), Dragapult 88/120/75/100/75/142 (600), Sprigatito 40/61/54/45/45/65 (310), Koraidon 100/135/115/85/100/135 (670).
- As outras 1015 espécies **não** passaram por verificação individual — os dados seguem as fontes acima, e qualquer erro pode ser corrigido no arquivo `source/pokedex.c` (uma linha por espécie).
- **Página de detalhes (`source/dados_extra.c`, gerado por `tools/gerar_dados.py` — não edite à mão, rode o gerador):**
  - **Altura e peso:** do banco de dados do **PokeAPI** (github.com/PokeAPI/pokeapi, `data/v2/csv/pokemon.csv` — forma padrão de cada espécie). Altura em decímetros, peso em hectogramas.
  - **TODOS os golpes (learnset completo):** do mesmo banco (PokeAPI, `pokemon_moves.csv` + `moves.csv`): para cada espécie, a união dos golpes do **grupo de versão mais recente** com dados para ela, limitado a **Legends: Z-A** (para não pegar dados provisórios de Mega Dimension e Champions); se a espécie não tem nada até lá, usa o grupo mais recente que tiver. Os 4 golpes principais da tabela (`source/pokedex.c`) são unidos à lista, para a lista completa nunca contradizer a comparação. Ordem alfabética. Total: **48.036 golpes** nas 1025 espécies (média 47 por espécie; mínimo 1 — Ditto, só Transform; máximo 234 — Mew).
  - **Evoluções e sugestão (nature + item):** do projeto irmão **Pokédex 3DS edition** (`source/guias.c`): a linha de evolução em pt-BR e o set singles (item, habilidade, nature). A sugestão é marcada **(SUGESTAO)** quando o set foi gerado por modelo (800 das 1025 espécies) e **(consagrado)** quando é set reconhecido de competitivo (225 espécies). Leia a sugestão como sugestão, não como fato oficial.
  - **Descrições das habilidades em pt-BR** (`source/habilidades_desc.h`, 286 habilidades): traduzidas/resumidas dos efeitos oficiais dos jogos. **7 descrições** estão marcadas com `[?] ` no início (Commander, Gulp Missile, Mycelium Might, Poison Puppeteer, Tera Shell, Toxic Chain, Wind Power) — são habilidades raras cujo efeito exato não foi confirmado na tradução; a descrição é a melhor aproximação.
  - **Formas usam os dados da espécie base** (learnset, altura, peso, evolução e sugestão) — aproximação documentada: formas regionais podem ter altura/peso e learnset um pouco diferentes da base.
- **Verificação automática:** `sh tools/check_sintaxe.sh` (sintaxe de todos os `.c` com stubs + harness de dados `tools/check_data.c`): **6.835 checagens, 0 falhas** — 1025 espécies, 297 formas (sanidade de todas), altura/peso/BST das 10 espécies acima, learnsets, evoluções, sugestões, 286 descrições de habilidades e a tabela de tipos.

## Ferramentas (`tools/`)

| Ferramenta | O que faz |
|---|---|
| `gerar_dados.py` | Gera `source/dados_extra.c/.h` a partir dos CSVs do PokeAPI + `guias.c` do Pokédex 3DS (`--download` baixa os CSVs; `--csv-dir` aponta para eles) |
| `download_sprites.py` | Baixa sprites para sobrescrever os embutidos no SD (`--dex 1-151`, `--dex all`, `--source pokeapi`/`official`, `--check` lista o que falta) |
| `sprites.zip` | Os 1314 PNGs embutidos (1025 espécies + 289 formas) — extraídos para `romfs/sprites/` pelo workflow antes do `make` |
| `check_sprites.py` | Confere o zip (1025 + 289/297, faltantes 284–291, PNG 96x96), bswap32, fallback da forma, build.yml sem cache de `tools/`, RSF 64MB e BGM em loop/silêncio sem dspfirm |
| `check_sintaxe.sh` | `gcc -fsyntax-only` com stubs + roda o harness de dados |
| `check_data.c` | Harness: contagens, 10 espécies conferidas à mão, learnsets, evoluções, sugestões, habilidades, tipos |
| `stubs/` | Headers mínimos de libctru/citro2d só para a checagem no PC (o build real é no GitHub Actions) |

## Imagens

Tema escuro, referência a Umbreon/Dark. `icon.png` (48x48), `banner.png` (256x128, "Pokémon Comparator" / "DarknessMetal7"), `gfx/top.png` (400x240, fundo da tela de cima) e `gfx/bottom.png` (320x240, fundo da tela de baixo) — os fundos são embutidos via tex3ds/bin2o, com fallback para fundo sólido se o carregamento falhar. O `bottom.png` é um recorte da região esquerda/central do `top.png` (céu noturno limpo, bom para texto).

## Build

- `make` com devkitARM + citro2d/citro3d (o primeiro build real é no **GitHub Actions** — não há devkitARM nesta máquina; o workflow `.github/workflows/build.yml` gera `.cia`, `.3dsx` e `.smdh`).
- UniqueId: **0xFF401** (diferente do Tomodachi Life Save Editor, 0xFF3FF, e do Pokémon Save Editor, 0xFF400). ProductCode: `CTR-P-PKCP`.
- Licença: o código do app é original; os dados seguem as fontes citadas acima. O lodepng (`source/lodepng.c/h`) é o LodePNG oficial, licença zlib, incluído para o build não depender de pacote portlibs.

## Limitações conhecidas

- **Visual novo (grade Opção A) ainda não testado em 3DS real** — o build é no GitHub Actions; o teste no console ainda precisa acontecer (o app não escreve em save nenhum).
- Sprites: embutidos no romfs — funcionam com zero arquivos no SD; o SD só serve como sobrescrita opcional (ver "Sprites").
- Orientação do sprite: verificada contra o código-fonte do tex3ds e do Anemone3DS — o sprite aparece de pé, sem correção (ver comentário em `source/sprite.c`).
- A lista de formas (botão **Formas**) tem 297 entradas; 8 delas (montarias Koraidon/Miraidon) mostram o sprite da espécie base por falta de sprite na fonte.
- Learnset: grupo de versão mais recente (até Legends: Z-A); golpes removidos em jogos mais novos podem não aparecer, exceto os 4 principais (sempre incluídos).
- Formas: altura, peso, learnset, evolução e sugestão são os da espécie base (aproximação).
- 7 descrições de habilidades marcadas com `[?] ` (ver "Dados e fontes").
