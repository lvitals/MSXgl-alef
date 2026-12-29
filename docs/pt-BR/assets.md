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
| `-mode sprt` | padrões 8×8, para sprites e tiles |
| `-bpc 1\|2\|4\|8\|16` | bits por pixel no `bmp` |
| `-trans 0xRRGGBB` | cor transparente |
| `-pal msx1\|msx2\|input n c...` | paleta para 2 e 4 bits |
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
superior direito, inferior direito), prontas para `VDP_LoadSpritePattern()`. O
`msximg` não comprime nem calcula paleta otimizada. As cores por linha da SCREEN 2
precisam vir de outra ferramenta ou ser escritas à mão.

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

| Módulo | Função | Para |
|---|---|---|
| `compress` | `RLEp_UnpackToRAM` | RAM; a mais simples |
| `compress/pletter` | `Pletter_UnpackToRAM`, `Pletter_UnpackToVRAM` | RAM, VRAM |
| `compress/bitbuster` | `Bitbuster_UnpackToRAM`, `Bitbuster_UnpackToVRAM` | RAM, VRAM |
| `compress/bitbuster2` | `Bitbuster2_UnpackToRAM` | RAM |
| `compress/lz48` | `LZ48_UnpackToRAM` | RAM |
| `compress/zx0` | `ZX0_UnpackToRAM` | RAM; em geral os menores dados |
| `tool/zx0_vram` | ZX0 | VRAM |

Aqui estão os descompressores; os compressores são as ferramentas usuais de cada
formato, executadas no seu computador. As versões para VRAM do Pletter e do
Bitbuster só alcançam os primeiros 16 KB. Descomprima com a tela apagada: leva
vários quadros.

`msxi` descomprime bitmaps recortados ou em RLE para a VRAM, e `mglv` toca
vídeos.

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
