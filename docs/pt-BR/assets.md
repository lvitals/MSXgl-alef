# Recursos do jogo

*[English](../en/assets.md)* · [Índice](README.md)

Os dados viram cabeçalhos C ou arquivos binários dentro do programa. Guarde os
originais (PNG, músicas, textos) num diretório como `datasrc/` e os resultados em
`content/`, com regras de Make entre eles.

## Imagens: msximg

O `msximg` recorta blocos de um PNG e escreve uma tabela C:

```sh
msximg sprites.png -out content/tiles.h -name g_Tiles -mode sprt \
       -pos 0 0 -size 8 8 -num 32 3 -l i8 0 0 1 1 0xFFFFFF
```

| Opção | Significado |
|---|---|
| `-out arquivo`, `-name tabela` | o cabeçalho e a tabela |
| `-pos x y` | primeiro bloco, em pixels |
| `-size x y`, `-num x y` | tamanho e quantidade de blocos |
| `-gap x y` | espaço entre os blocos |
| `-mode bmp` | pixels, para os modos bitmap (padrão) |
| `-mode sc2` a `sc12`, `gm2i` | os dados de um modo de tela, [abaixo](#imagens-inteiras) |
| `-mode sprt` | padrões 8×8, para sprites e tiles |
| `-bpc 1\|2\|4\|8\|16` | bits por pixel no `bmp` |
| `-color p1\|p2\|p4\|p6\|rgb8\|rgb16\|yjk\|yjkp\|yuv\|yuvp` | o formato dos pixels, no lugar de `-bpc` |
| `-trans 0xRRGGBB` | cor transparente |
| `-pal msx1\|msx2\|input n c...\|custom` | paleta; `custom` a calcula a partir da imagem |
| `-compress formato`, `-split n` | comprime as tabelas e as divide ([abaixo](#dados-comprimidos-e-divididos)) |
| `-l i8\|i16\|e8\|e16 x y nx ny cores...` | uma camada no `sprt`: os pontos dessas cores (`i`) ou das outras (`e`) |
| `-copy [arquivo]`, `-nodate`, `-notitle` | comentários do cabeçalho; `-nodate` mantém a saída estável |

Um sprite de várias cores tem um `-l` por camada:

```sh
msximg data.png -out hero.h -name g_Hero -mode sprt -pos 0 128 -size 16 16 -num 13 1 \
       -trans 0xFF00FF -nodate \
       -l i16 0 0 1 1 0x311433 \
       -l i16 0 0 1 1 0xFDF3F1 0xBAD6D2 \
       -l i16 0 0 1 1 0xEB8929 0xC0524B
```

As camadas `i16` saem na ordem do VDP (superior esquerdo, inferior esquerdo,
superior direito, inferior direito), prontas para `VDP_LoadSpritePattern()`.

### Imagens inteiras

`-mode` recebe um modo de tela; `-pos` e `-size` são a área da imagem:

| Modo | Tabelas | Conteúdo |
|---|---|---|
| `sc2`, `sc4` (`gm2`) | `_Names`, `_Patterns`, `_Colors` | tiles 8×8 sem repetição, duas cores em cada linha de 8 pixels |
| `gm2i` | `_Names`, `_pattern1`, `_color1`, `_pattern2`, `_color2` | SCREEN 2 em dois quadros para mostrar alternados: as cores se misturam (a tela treme) |
| `sc3` (`mc`) | `_Names`, `_Patterns` | blocos de 4×4 pixels |
| `sc5`, `sc7` | uma | 16 cores |
| `sc6` | uma | 4 cores; precisa de `-pal input` ou `custom` |
| `sc8` | uma | 256 cores fixas |
| `sc12`, e `sc10` com paleta | uma | YJK: 4 pixels dividem o matiz |

Para o V9990, `-color` tem `p2`, `p4`, `p6` (64 cores), `rgb8`, `rgb16`, `yjk`,
`yjkp`, `yuv` e `yuvp`.

Na SCREEN 2, as linhas com mais de duas cores ficam com as duas melhores, e a
ferramenta diz quantas são. Uma tela inteira em geral tem mais de 256 tiles:
`-tiles3banks` dá a cada terço da tela os seus padrões e as suas cores
(`_Patterns0` a `_Patterns2`). `-offset n` é o número do primeiro tile, e
`-tilesunique` mantém os tiles repetidos.

`-pal custom` escreve também `_palette`, para `VDP_SetPalette()`:

| Opção | Significado |
|---|---|
| `-pal16` | a tabela tem também a cor 0: o padrão de `VDP_USE_PALETTE16` no MSX2 |
| `-paloff n`, `-palcount n` | primeira cor e quantidade de cores; as outras ficam livres para os sprites |
| `-pal24` | 5 bits por componente, para `V9_SetPalette()` |

Se a imagem não tem mais cores que a paleta, todas estão lá; senão, ficam as que
menos a alteram. A cor 0 é a transparente (`-trans`). Não há dithering: faça-o na
própria imagem.

### Dados comprimidos e divididos

`-compress` recebe um formato do `msxzip` ([Compressão](#compressão)). `-split n`
divide cada tabela em `nome_0`, `nome_1`..., de no máximo `n` bytes *já comprimidos*
(`16K` é um segmento), sempre entre duas linhas ou dois tiles. Um nome terminado em
`.bin` grava só os bytes, um arquivo por tabela, para o `RAWFILES`; `-tabdef`
acrescenta um `_def.h` com `NOME_SIZE`, `NOME_FROM` (a posição da parte nos dados
descomprimidos) e `NOME_UNPACKED`.

```sh
msximg sunset.png -out build/sc12.bin -name sc12 -mode sc12 -compress zx0 -split 16K -tabdef
```

```c
ZX0_UnpackToVRAM_128K(parte1, SC12_1_FROM, 0);
```

`projects/samples/s_image.mk` tem as regras completas.

No Makefile, *depois* do `include`:

```make
content/hero.h: datasrc/data.png
	$(MSXBIN)msximg datasrc/data.png -out $@ -name g_Hero ... -nodate
$(PROG): content/hero.h
```

`projects/samples/Makefile` tem regras completas em `make content`.

## Fontes de letra

Uma fonte é uma tabela com cabeçalho de 4 bytes: tamanho dos dados, tamanho do
caractere, primeiro e último caractere. Há cerca de 50 em `engine/content/font/`,
para tiles e bitmaps, inclusive os conjuntos japonês, cirílico, árabe, coreano e
europeu do MSX:

```c
#include "font/font_mgl_sample8.h"
```

As cinco `font_notjam_*8.h` são fontes 8×8 de Not Jam, com licença CC0. A
`font_notjam_crooked8.h` tem um bloco no lugar de `&`, `'` e `` ` ``.

## Dados na ROM

Declare os dados como `const`: sem isso eles vão para o `.data`, que gasta ROM *e*
RAM.

```c
const u8 g_Level1[32 * 24] = { ... };
```

Um arquivo binário entra com `INCLUDE_BIN(rotulo, "arquivo.bin")`, que declara
`rotulo` como o primeiro byte dele. Numa ROM com mapper, use uma destas formas:

**Fontes de segmento.** `NAME_s<segmento>_b<banco>.c` é compilado naquele
segmento e visto no endereço daquele banco:

```c
// mygame_s4_b3.c: segmento 4, visto no banco 3 (0xA000 no ASCII-8)
#include "msxgl.h"
const u8 g_Level1[32 * 24] = { ... };
```

**Arquivos brutos.** `RAWFILES` põe arquivos em segmentos, e gera as posições em
`NAME_rawdef.h`:

```make
RAWFILES = 5:content/tiles.plt 5:content/intro.plt 6:content/song.akg
```

```c
#include "mygame_rawdef.h"
SET_BANK_SEGMENT(3, TILES_PLT_SEG);
const u8* data = (const u8*)(0xA000 + TILES_PLT_REL);   // TILES_PLT_SIZE bytes
```

Um arquivo maior que um segmento continua nos seguintes: troque o segmento
durante a leitura. As definições só são refeitas com o Makefile; depois de mudar o
tamanho de um arquivo bruto, rode `make clean`.

## Compressão

| Módulo | Formato | Compressor |
|---|---|---|
| `compress` | RLEp: valor padrão, bytes repetidos, pares, dados brutos | `msxzip -rlep` |
| `compress/rle0` | RLE0: sequências de zeros e dados brutos; o mais rápido | `msxzip -rle0` |
| `compress/rle4` | RLE4: sequências de valores de 4 bits, para imagens de 16 cores | `msxzip -rle4` |
| `compress/rle8` | RLE8: sequências de bytes | `msxzip -rle8` |
| `compress/rleb` | RLEb: sequências de bits, para gráficos de 1 bit (fontes, máscaras); outros dados ficam maiores | `msxzip -rleb` |
| `compress/pletter` | Pletter; até 64 KB | `msxzip -pletter` |
| `compress/bitbuster`, `compress/bitbuster2` | Bitbuster 1.2 e 2 | `msxzip -bitbuster`, `-bitbuster2` |
| `compress/lz48` | LZ48 | `msxzip -lz48` |
| `compress/zx0` | ZX0; em geral os menores dados | `msxzip -zx0` |

Cada formato tem as mesmas funções (`ZX0_`, `RLEp_`, `Pletter_`...):

| Função | Para |
|---|---|
| `ZX0_UnpackToRAM(source, dest)` | RAM |
| `ZX0_UnpackToVRAM_16K(source, dest)` | os primeiros 16 KB da VRAM, em qualquer máquina |
| `ZX0_UnpackToVRAM_128K(source, destLow, destHigh)` | os 128 KB da VRAM; não existe em programas que rodam no MSX1 |
| `ZX0_UnpackToVRAM(...)` | uma das duas, conforme `COMPRESS_VRAM_ADDR` |

O `msxzip` comprime todos eles, então os dados podem sair do `make`. Os dados dos
compressores dos autores de cada formato também servem.

```sh
msxzip -zx0 level.bin -o level.zx0
msxzip -rlep level.bin -o level.rlep -def auto
msxzip -rle4 image.bin -o image.rl4
```

O resultado é descomprimido e comparado antes de ser gravado. O ZX0 procura os
menores dados: alguns segundos para cada 16 KB; `-quick` procura menos longe, para
dados maiores. `-incsize` grava o tamanho antes dos dados Pletter, que o
descompressor não lê.

Os dados RLE terminam com um 0, de que os descompressores precisam. No RLEp, `-def`
dá o valor padrão (`auto` procura o melhor), `-nodef` acompanha
`COMPRESS_USE_RLEP_DEFAULT=FALSE`, `-nozero` acompanha
`COMPRESS_USE_RLEP_FIXSIZE=TRUE` (só para RAM) e `-mask` acompanha
`COMPRESS_USE_RLEP_MASK=TRUE`. Esta última opção lê os dados RLEp do MSXzip 1.6,
em que os blocos do tipo 2 são diferentes: 6 bytes a partir de 2 valores. Os dois
lados precisam usar o mesmo tipo.

As opções das funções para VRAM, em `msxgl_config.h`:

| Opção | Valores |
|---|---|
| `COMPRESS_VRAM_ADDR` | `VDP_VRAM_ADDR_14` (padrão) ou `VDP_VRAM_ADDR_17`: parâmetros de `*_UnpackToVRAM` |
| `COMPRESS_DI_MODE` | interrupções desligadas enquanto o endereço da VRAM é definido (`COMPRESS_DI_LOOP`, padrão), durante toda a função (`_FULL`) ou nunca (`_NONE`, se a rotina de interrupção não usa o VDP) |
| `COMPRESS_WRITE_MODE` | `COMPRESS_WRITE_SAFE` (padrão) ou `_QUICK`, para a tela apagada |

No MSX1, Pletter e Bitbuster têm opções próprias no lugar das duas últimas:
`PLETTER_DI_MODE`, `PLETTER_WRITE_MODE` e `BITBUSTER_WRITE_MODE`. Nos modos
padrão, uma rotina de interrupção que acessa a VRAM ou o R#14 precisa de
`COMPRESS_DI_FULL`.

Descomprimir para a VRAM é mais lento nos formatos que copiam dados já
descomprimidos (todos menos os RLE) e leva vários quadros: faça isso com a tela
apagada ou numa página que não está visível.

`msxi` descomprime bitmaps recortados ou em RLE para a VRAM.

## Vídeos: msximg -mode mgv

Um vídeo é um conjunto de imagens de 256 ou 512 pixels de largura (até 212 linhas):
uma abaixo da outra em um PNG (`-size` e `-num`), ou em arquivos numerados. O
`msximg` faz uma paleta para todas e codifica as diferenças entre os quadros:

```sh
ffmpeg -i in.mp4 -vf scale=256:144,fps=10 frames/%04d.png
msximg frames/%04d.png -out build/intro.bin -mode mgv -pal custom -pal16 -frameskip 6
```

| Opção | Significado |
|---|---|
| `-color` | `p4` (SCREEN 5 e 7, padrão), `p2` (6), `rgb8` (8), `yjkp` (10), `yjk` (12) |
| `-frameskip n`, `-freq` | quadros da tela para um do vídeo (1 a 15, padrão 6), de 60 (padrão) ou 50 Hz |
| `-double` | para os dois buffers do player: sem corte na imagem, dados maiores |
| `-loop` | volta ao primeiro quadro no fim |
| `-seg` | tamanho dos segmentos: `16K` (padrão), `8K` ou `0` (um só) |
| `-load n` | parte do tempo que o decodificador pode usar, em % (padrão 85). As interrupções não são contadas. Se um quadro precisar de mais, o `msximg` avisa: use menos linhas ou um `-frameskip` maior |
| `-head` | `full` (padrão), `short` ou `none` (com `MGV_HAS_HEADER=FALSE`) |

O player (`mgv/mgv_player`, MSX2) tem o formato em opções do `msxgl_config.h`, que
precisam de `LIBSRC` para mudar: `MGV_USE_DOUBLE_BUFFER`, `MGV_FORMAT_WIDTH`,
`MGV_FORMAT_BPP` e `MGV_FORMAT_POS_Y` (primeira linha na tela). O padrão é um buffer,
em SCREEN 5. `MGV_Decode` vai no laço principal e `MGV_VBlankHandler` no hook da
interrupção, com o segmento do vídeo visível; o callback de eventos troca o segmento:

```c
void VideoEvent(u8 event)
{
	if (event == MGV_CMD_END_SEGMENT)
	{
		SET_BANK_SEGMENT(1, GET_BANK_SEGMENT(1) + 1);
		MGV_Jump((const u8*)0x8000);
	}
}
```

`s_video` é o exemplo completo, e `engine/src/mgv/mgv.txt` descreve o formato. Os
vídeos do antigo módulo `mglv` precisam ser refeitos.

## Cinemáticas: mgc

Uma cinemática é uma tabela de comandos: muda a tela, carrega tiles e sprites,
escreve textos, escurece a paleta, toca música e vídeos, e espera. Os dados ficam em
uma tabela de assets, cada um com seu segmento:

```c
const MGC_Asset g_Assets[] =
{
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_TEXT, 0, (const u8*)g_Text, 0 },
	{ MGC_ASSET_LOC_ABSOLUTE | MGC_ASSET_TYPE_MOVIE, INTRO_BIN_SEG, (const u8*)0xA000, 0 },
};
const MGC_Header g_Header = MGC_HEADER(MGC_OPTION_LOOP, numberof(g_Assets));
const u8 g_Commands[] =
{
	MGC_OP_PRINT_TXT_SEQ, 0, 4,			// Um caractere a cada 4 quadros
	MGC_OP_WAIT_ALL_TASK,
	MGC_OP_SCR_MODE, VDP_MODE_SCREEN5,
	MGC_OP_MOVIE_PLAY, 1,
	MGC_OP_WAIT_TASK, MGC_TASK_MOVIE_PLAY,
	MGC_OP_END
};
```

`MGC_InitializeEx(&g_Header, g_Assets, g_Commands)` inicia. `MGC_Update` é chamada
uma vez por quadro, e `MGC_InterruptHandler` no hook da interrupção. O módulo funciona
com qualquer mapper e qualquer player de música: o programa fornece a função que troca
o segmento dos dados (`MGC_SetSegmentCallback`) e as funções do player
(`MGC_SetAudio`). `s_cine` é o exemplo completo; os comandos estão em
`mgc/mgc_player.h` e as regras em `engine/src/mgc/mgc.txt`.

Com `LIBSRC`, tire o que a cinemática não usa: `MGC_USE_TILE`, `MGC_USE_SPRITE`,
`MGC_USE_PRINT`, `MGC_USE_PALETTE`, `MGC_USE_AUDIO` e `MGC_USE_MOVIE`.
`MGC_COMPRESS` é o formato dos assets comprimidos (`MGC_COMPRESS_PLETTER` por padrão;
`_BITBUSTER`, `_ZX0` ou `_NONE`), `MGC_TASK_MAX` e `MGC_CALL_MAX`, os limites de
tarefas e de chamadas aninhadas.

## Localização: msxloc

Escreva os textos em UTF-8, uma seção por idioma:

```ini
[en]
Title = "MY GAME"
Start = "Press space"

[pt]
Title = "MEU JOGO"
Start = "Aperte espaço"
```

```make
MODULES   = system bios vdp print input memory localize
LOCFILES  = datasrc/text.ini
LOCOUTPUT = content/text.h
LOCSTRUCT = g_LocData
```

```c
#include "localize.h"
#include "content/text.h"

Loc_Initialize(g_LocData, TEXT_MAX);
Loc_SetLanguage(LANG_PT);
Print_DrawText(Loc_GetText(TEXT_TITLE));
```

O `msxloc` converte o texto para o conjunto de caracteres MSX do idioma: carregue
uma fonte correspondente (por exemplo `font_bios_latin.h`). Um caractere sem
equivalente vira 0x1C. No `.ini`, `@Offset` desloca os códigos e `@Charset` lista
os caracteres de uma fonte própria. `LOCSPLIT = 1` separa os números num arquivo
`_def.h`, o que permite deixar os textos num segmento da ROM.

O idioma do teclado na BIOS (`Sys_GetBIOSInfo()` e o byte seguinte) é um bom
padrão; ainda assim, ofereça a escolha no menu.

## Arquivos no disco

```make
TARGET    = DOS1
DISKFILES = content/IMAGE.SC8 content/PALETTE.SC8
DISKSIZE  = 720K
```

O `msxdsk` os grava com nomes 8.3, junto do programa e do MSX-DOS. Leia-os com
`dos`: funções FCB no MSX-DOS 1, handles no MSX-DOS 2.
