# Sistema de build

*[English](../en/build-system.md)* · [Índice](README.md)

Um projeto é um `Makefile` com variáveis que inclui o `msxgl.mk`. Nada mais é
gerado nem configurado.

## Comandos do projeto

| Comando | Efeito |
|---|---|
| `make` | monta o programa, e o disco dele |
| `make run` | roda no emulador |
| `make DEBUG=1 debug` | roda sob o gdb |
| `make clean` | apaga o `build/` |

## Variáveis

### Programa

| Variável | Padrão | Significado |
|---|---|---|
| `NAME` | | nome do programa |
| `SRCS` | | fontes `.c` e `.asm` |
| `MODULES` | | módulos do engine, por exemplo `vdp game/pawn` |
| `MACHINE` | `1` | `1 2 12 2K 2P 22P 122P TR 0 2PP TRP 3` |
| `TARGET` | | [formato do programa](architecture.md#formatos-de-programa) |
| `BUILD` | `build` | diretório de saída |
| `COPYTO` | | copia o programa para este caminho |

Valores de `MACHINE`: `1` MSX1, `2` MSX2, `2K` MSX2 coreano, `2P` MSX2+, `TR`
turbo R, `0` MSX0, `2PP` MSX2++, `TRP` turbo R+, `3` MSX3. `12`, `22P` e `122P`
atendem cada máquina citada, com a escolha durante a execução.

### Compilação

| Variável | Padrão | Significado |
|---|---|---|
| `OPTIM` | `SPEED` | `SPEED` (`-O2`), `SIZE` (`-Os`) ou `DEFAULT`, para os seus fontes |
| `DEBUG` | `0` | `1` grava também o `NAME.elf` para o gdb; o programa sai idêntico |
| `OPTIONS` | | opções do engine, `NOME=valor ...`, sem espaços no valor |
| `LIBSRC` | | diretório dos fontes do engine: compila os `MODULES` com as suas `OPTIONS` e `OPTIM` |
| `ADDLIBS` | | [bibliotecas](#bibliotecas) suas para ligar |
| `UNITY` | `0` | `1` com `LIBSRC`: engine e programa compilados numa unidade só, menor |

### Bibliotecas

`TARGET = LIB` gera `build/lib<NAME>.a` a partir de `SRCS`, para código usado por
vários programas:

```make
NAME    = boxes
SRCS    = boxes.c boxes_asm.asm
MACHINE = 1
TARGET  = LIB
LIBFOR  = ROM_32K
include $(MSXGL)/msxgl.mk
```

Um programa a liga com `ADDLIBS = ../boxes/build/libboxes.a`, e recebe dela só os
objetos que usa. O engine não está na biblioteca: o programa lista em `MODULES` os
módulos que ela chama. `LIBFOR` é um formato desses programas, para os cabeçalhos
que dependem dele; `MACHINE` e `OPTIONS` precisam ser iguais dos dois lados.
`projects/tests/library` é um exemplo.

### Vídeo

| Variável | Padrão | Significado |
|---|---|---|
| `VIDEO_FREQ` | `AUTO` | `AUTO`, `50HZ` ou `60HZ` ([detalhes](making-a-game.md#50-e-60-hz)) |

### ROM

| Variável | Padrão | Significado |
|---|---|---|
| `ROMSIZE` | `128` | tamanho de uma ROM com mapper, em KB |
| `MAINSEGS` | o do mapper | segmentos do programa principal |
| `SEGMENTS` | `NAME` | nome base dos fontes de segmento |
| `RAWFILES` | | `segmento:arquivo ...` |
| `BANKEDCALL` | `0` | `1` inclui as rotinas `set_bank` e `get_bank`, para assembly (segmentos 0 a 255) |

### Boot e interrupções

| Variável | Padrão | Significado |
|---|---|---|
| `CHECKVERSION` | `0` | `1` confere a máquina no boot; não com `2K`, `TRP`, `3` |
| `SKIPBOOT` | `SKIP_NONE` | `SKIP_ALL`: a tecla pula a ROM; `SKIP_DELAY`: pula o disco |
| `SKIPKEY` | `ESC` | `F4 F5 ESC TAB STOP BS SELECT RETURN` |
| `DELAYBOOT` | `0` | `1` inicia a ROM depois do sistema de disco |
| `ISR` | `VBLANK` | `VBLANK VHBLANK V9990 ALL` |
| `RAMISR` | `RAMISR_NONE` | `RAMISR_PAGE0 RAMISR_SEGMENT0 RAMISR_PAGE3` |
| `BIOSRELEASE` | `0` | `1` chama a sua `BIOS_OnRelease()` antes de a BIOS sair da página 0 |

Veja [Interrupções](architecture.md#interrupções).

### Assinaturas

| Variável | Padrão | Significado |
|---|---|---|
| `ROMSIGN` | `0` | `1` grava na ROM o formato dela, para emuladores e gravadores |
| `APPSIGN` | `0` | `1` grava a assinatura da aplicação, que também protege as gravações |
| `APPCOMPANY`, `APPID` | `GL`, `00` | os dois caracteres de cada uma; use os seus |

### Endereços

| Variável | Padrão | Significado |
|---|---|---|
| `CODEADDR` | o do target | início do programa |
| `RAMADDR` | o do target | início das variáveis |

### Disco e MSX-DOS

| Variável | Padrão | Significado |
|---|---|---|
| `DISKFILES` | | arquivos acrescentados ao disco |
| `DISKSIZE` | `720K` | `720K` ou `360K` |
| `DOSARGS` | `1` | `1` passa `argc` e `argv` ao `main` |

### Localização

`LOCFILES`, `LOCOUTPUT` (`localization.h`), `LOCSTRUCT` (`g_LocData`) e
`LOCSPLIT` (`0`): veja [Recursos do jogo](assets.md#localização-msxloc).

### Onde estão as ferramentas

| Variável | Padrão | Significado |
|---|---|---|
| `ALEFC` | `alefc` | o compilador |
| `MSXGL` | SDK instalado | o SDK |
| `MSXBIN` | ferramentas instaladas | o diretório delas, terminado em `/` |
| `FMSX`, `GDB` | `fmsx`, `gdb` | emulador e depurador |
| `FMSXFLAGS` | conforme `MACHINE` e `VIDEO_FREQ` | opções do emulador; contradizer `VIDEO_FREQ` é erro |

## Opções do engine

`engine/config/msxgl_config.h` tem todas as opções, com comentários: modos de
tela, buffers de som, recursos de cada módulo. As bibliotecas instaladas são
compiladas com esses valores.

> **`OPTIONS` sozinha só afeta os seus fontes.** A biblioteca pré-compilada
> mantém os valores dela, e o build avisa. Se a opção muda o tamanho de uma
> estrutura ou o código de um módulo, o programa e a biblioteca discordam. Por
> exemplo, `PAWN_USE_RT_LOAD` acrescenta um campo ao `Pawn`.

Para mudar uma opção de verdade, compile o engine junto do projeto:

```make
MODULES = system bios vdp print input memory game/pawn math sprite_fx
OPTIONS = PAWN_USE_RT_LOAD=TRUE PAWN_USE_SPRT_FX=TRUE
LIBSRC  = /caminho/msxgl-alef/engine/src
```

Com `LIBSRC`, liste em `MODULES` **todos** os módulos usados, inclusive os que
outros precisam; o linker diz o que falta.

Para tudo que você monta, edite o `msxgl_config.h`, e monte e instale o SDK de
novo.

Opções que vale conhecer:

| Opção | Padrão | Efeito |
|---|---|---|
| `VDP_ISR_SAFE_MODE` | `VDP_ISR_SAFE_DEFAULT` | proteção dos acessos ao VDP contra interrupções |
| `GAME_USE_SYNC_50HZ` | `TRUE` | 50 quadros de lógica por segundo nas máquinas de 60 Hz |
| `PAWN_TILEMAP_SRC`, `PAWN_BORDER_*`, `PAWN_COL_*` | por máquina | colisões |
| `PSG_ACCESS` | `PSG_INDIRECT` | buffer enviado por `PSG_Apply()`, ou direto |
| `PSG_CHIP` | `PSG_INTERNAL` | soma dos PSGs a usar, veja [vários PSGs](audio.md#vários-psgs) |
| `AKY_USE_SFX` | `FALSE` | efeitos sonoros nos players Arkos AKY |
| `LIGHTGUN_DRIVER` | todas | as pistolas de luz aceitas |
| `LIGHTGUN_FRAME_DURATION`, `LIGHTGUN_FRAME_LATENCY` | 2, 4 | detecção da Phenix, em quadros |
| `LIGHTGUN_USE_UPDATE`, `LIGHTGUN_USE_CALIBRATE` | `TRUE` | detecção da Phenix, e a calibração |
| `PSG_`, `SCC_`, `MSXMUSIC_`, `MSXAUDIO_`, `OPL4_`, `OPNA_USE_CHANNEL` | `FALSE` | estado dos canais |
| `OPL4_USE_WAVE`, `OPL4_USE_RESUME` | `TRUE` | memória de ondas do Moonsound; pausa e retomada |
| `OPNA_USE_ADPCM`, `OPNA_USE_RESUME` | `TRUE` | amostras do Makoto; pausa e retomada |
| `VGM_USE_*`, `LVGM_USE_*` | chips comuns | chips dos players VGM e lVGM |
| `AYFX_BUFFER` | `AYFX_BUFFER_PT3` | onde os efeitos são escritos |
| `ARKOS_BUFFER_ADDR` | por máquina | variáveis dos players Arkos |
| `SCROLL_SRC_*`, `SCROLL_DST_*` | 128×24, 32×20 | mapa e janela do scroll |
| `PRINT_COLOR_NUM` | 8 ou 12 | linhas de cor dos caracteres |
| `MEM_USE_FASTCOPY`, `MEM_USE_FASTSET` | `FALSE` | cópias desenroladas |
| `RANDOM_8_METHOD`, `RANDOM_16_METHOD` | Ion, XOR shift | gerador aleatório |

## Quando o programa não cabe

Em ordem de esforço:

1. Confira se as tabelas são `const`, e comprima os dados.
2. `OPTIM = SIZE`: código repetido vira rotina; menor, um pouco mais lento.
3. `LIBSRC`, com os recursos que você não usa desligados em `OPTIONS`
   (`VDP_USE_MODE_G5=FALSE PRINT_USE_FORMAT=FALSE`...). `projects/targets` tem um
   conjunto mínimo, para ROMs de 8 KB.
4. `UNITY = 1`.
5. Uma ROM com mapper, com os dados em segmentos.

## Dependências

O programa é refeito quando mudam os `SRCS`, o `Makefile` ou a biblioteca. O build
**não acompanha** cabeçalhos, fontes de segmento, arquivos brutos nem variáveis
dadas na linha de comando. Acrescente os que você edita, depois do `include`:

```make
include $(MSXGL)/msxgl.mk
$(PROG): $(wildcard *.h content/*.h mygame_s*_b*.c)
```

Um fonte de segmento novo, um arquivo bruto com outro tamanho, ou outro `TARGET`
ou `MACHINE` na linha de comando exigem `make clean`.

Para montar variantes, dê um diretório a cada uma:

```sh
make MACHINE=2 VIDEO_FREQ=50HZ BUILD=build/pal
```

## Ferramentas

| Ferramenta | Uso |
|---|---|
| `msxtool` | o trabalho com arquivos do build: `mkdir`, `rm`, `cp`, `ar`, `size`, `newer`, `rawid` |
| `msxdsk` | imagem de disco FAT12: `msxdsk -o out.dsk [-size 720\|360] [-boot arquivo] [-n NOME] arquivos...` |
| `msximg` | PNG para tabelas C ou arquivos binários, em todo modo de tela ([Recursos](assets.md#imagens-msximg)) |
| `msxloc` | textos para tabelas C ([Recursos](assets.md#localização-msxloc)) |
| `msxzip` | compressor: ZX0, Pletter, Bitbuster, LZ48 e RLE ([Recursos](assets.md#compressão)) |

São programas C99 sem dependências.

## Montar o SDK

| Comando, na raiz | Efeito |
|---|---|
| `make -j4` | ferramentas e bibliotecas em `build/msxgl` |
| `make libs`, `make lib-2` | as bibliotecas, ou as de uma máquina |
| `make projects` | modelos, samples, formatos e testes |
| `make install`, `make uninstall` | `PREFIX`, `DESTDIR` |
| `make clean` | apaga o SDK e os builds dos projetos |

As bibliotecas são refeitas quando um arquivo de `engine/src`, `engine/content` ou
`engine/config` é mais novo. Depois de atualizar o `alefc`, rode `make clean`.
