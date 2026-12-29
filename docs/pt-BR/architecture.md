# Arquitetura

*[English](../en/architecture.md)* · [Índice](README.md)

* [Memória de um MSX](#memória-de-um-msx)
* [Formatos de programa](#formatos-de-programa)
* [Escolher o formato](#escolher-o-formato)
* [Boot](#boot)
* [RAM](#ram)
* [Interrupções](#interrupções)
* [Mappers de ROM](#mappers-de-rom)
* [Bibliotecas](#bibliotecas)

## Memória de um MSX

O Z80 vê 64 KB em quatro páginas de 16 KB. Cada página mostra um *slot*: a BIOS,
um cartucho, a RAM...

| Página | Endereços | No boot |
|---|---|---|
| 0 | 0x0000–0x3FFF | BIOS |
| 1 | 0x4000–0x7FFF | cartucho |
| 2 | 0x8000–0xBFFF | cartucho ou RAM |
| 3 | 0xC000–0xFFFF | RAM; o sistema usa de 0xF380 para cima |

Os 16 KB (MSX1) ou 64–128 KB (MSX2) de memória de vídeo ficam à parte, atrás do
VDP.

## Formatos de programa

`TARGET` é o nome de um arquivo de `engine/target/`:

| Target | Código | Variáveis | Observações |
|---|---|---|---|
| `ROM_8K`, `ROM_16K` | 0x4000 | 0x8000 | precisa de 32 KB de RAM |
| `ROM_8K_P2`, `ROM_16K_P2` | 0x8000 | 0xC000 | inicia na página 2 |
| `ROM_32K` | 0x4000–0xBFFF | 0xC000 | a escolha comum |
| `ROM_48K`, `ROM_64K` | 0x4000–0xBFFF | 0xC000 | mais dados nas páginas 0 e 3 |
| `ROM_48K_ISR`, `ROM_64K_ISR` | o mesmo | 0xC000 | interrupção própria; a página 0 é o cartucho |
| `ROM_ASCII8`, `ROM_KONAMI`, `ROM_KONAMI_SCC` | 0x4000–0xBFFF | 0xC000 | segmentos de 8 KB, até 2 MB |
| `ROM_ASCII16` | 0x4000–0xBFFF | 0xC000 | segmentos de 16 KB, até 4 MB |
| `ROM_NEO8`, `ROM_NEO16`, `ROM_ASCII16X`, `ROM_YAMANOOTO`, `ROM_POPOLON` | 0x4000–0xBFFF | 0xC000 | cartuchos flash modernos, mais de 256 segmentos |
| `DOS1`, `DOS2` | 0x0100 | após o código | `.com`, com imagem de disco |
| `DOS0` | 0x0100 | após o código | disco que dá boot sozinho, sem MSX-DOS |
| `DOS2_MAPPER` | 0x4000 | 0xC000 | programa com mapper na memória mapeada do MSX-DOS 2 |
| `BIN_DISK`, `BIN_TAPE` | 0x8000 | após o código | para `BLOAD"...",R` |
| `BIN_USR` | 0xC000 | após o código | rotina `USR` do BASIC |
| `RAW` | `CODEADDR` | após o código | um driver; `CODEADDR` é obrigatório |
| `LIB` | | | não é um programa: uma [biblioteca](build-system.md#bibliotecas) para outros |

`ROM_POPOLON` usa o modo de mapper de 16 bits das edições Game e Developer do
cartucho, até 16 MB. Para uma ROM de até 2 MB, use `ROM_KONAMI_SCC`, que funciona em
todas as edições.

Nomes curtos: `ROM` = `ROM_32K`, `ROM_K4` = `ROM_KONAMI`, `ROM_K5` =
`ROM_KONAMI_SCC`, `DOS` = `DOS1`, `BOOT` = `DOS0`, `BIN` e `BAS` = `BIN_DISK`,
`USR` = `BIN_USR`, `DRIVER` = `RAW`.

Numa ROM de 48 ou 64 KB, o programa principal fica nas páginas 1 e 2. As outras
recebem os fontes `NAME_p0.c` e `NAME_p3.c`, ligados nos seus endereços. Para
lê-las, o programa precisa selecionar o cartucho naquela página
(`Sys_SetPageSlot()`). A página 3 também contém as variáveis, a pilha e a área do
sistema: leia os dados dela com cuidado, em geral por leitura entre slots.

## Escolher o formato

* **Cabe em 32 KB?** `ROM_32K`: o mais simples, e funciona em qualquer lugar.
* **Mais dados, cartuchos comuns**: `ROM_ASCII8` (blocos pequenos) ou
  `ROM_ASCII16` (blocos grandes).
* **Música SCC**: `ROM_KONAMI_SCC`, num cartucho com o chip.
* **Precisa de arquivos**: `DOS1`, compatível com todo drive; `DOS2` para
  diretórios e handles.
* **Boot do disquete sem sistema**: `DOS0`.

## Boot

O código inicial (`crt0`) de uma ROM:

1. guarda o slot do cartucho (`g_ROMSlotID`) e confere a máquina
   (`CHECKVERSION`); numa mais antiga mostra um aviso, e C continua assim mesmo;
2. pula a ROM se o usuário segurar `SKIPKEY` (`SKIPBOOT = SKIP_ALL`);
3. espera o sistema de disco com `DELAYBOOT = 1`;
4. põe a pilha no topo da memória livre e o heap depois das variáveis;
5. seleciona o cartucho na página 2 (e na 0, nos formatos `_ISR`);
6. prepara o mapper, copia o `.data` e zera o `.bss`;
7. liga as interrupções e chama `main()`. Retornar dela reinicia a máquina.

Um programa MSX-DOS recebe `main(int argc, char** argv)` com `DOSARGS = 1` e sai
com `DOS_Exit0()` (MSX-DOS 1), `DOS_Exit()` (MSX-DOS 2) ou `BIOS_Exit()`.

## RAM

Com as variáveis em 0xC000 há **13.184 bytes** até 0xF380, divididos entre:

```
0xC000  .data e .bss     as suas variáveis e as dos módulos
        heap             cresce para cima   Mem_HeapAlloc(), Mem_DynamicAlloc()
        ...
        pilha            cresce para baixo, a partir de HIMEM
0xF380  variáveis do sistema
```

* Com um drive de disco, HIMEM é menor: cerca de 0xDE79 numa configuração
  observada. O linker não sabe disso, e só confere 0xF380. Um jogo com
  `DELAYBOOT = 1` precisa ficar bem abaixo. Segurar SHIFT no boot costuma
  desligar o drive.
* Confira o uso em `build/NAME.map` e, no programa, com `Mem_GetHeapSize()`, o
  espaço entre o heap e a pilha.
* Vetores grandes devem ser globais, não ficar na pilha.
* `const` mantém a tabela na ROM. Sem ele, ela gasta RAM também.
* `RAMADDR` muda o endereço das variáveis.

## Interrupções

O VDP interrompe a CPU a cada quadro (V-blank) e, opcionalmente, numa linha
(H-blank, MSX2). Há dois jeitos de tratar.

### Hooks da BIOS (o padrão)

```c
BIOS_SetHookCallback(H_TIMI, VBlankHook);   // cada V-blank, depois da verificação da BIOS
VDP_EnableVBlank(TRUE);
...
BIOS_ClearHook(H_TIMI);                     // antes de sair
```

A BIOS continua lendo o teclado e atualizando o seu relógio, o que leva um tempo
variável. `H_KEYI` é chamado em toda interrupção, e serve para a de linha.

### Rotina de interrupção própria

Com os formatos `_ISR` e NEO, ou com `RAMISR`, a rotina do crt0 chama as suas
funções direto, sem a BIOS:

| `ISR` | Você escreve |
|---|---|
| `VBLANK` | `void VDP_InterruptHandler()` |
| `VHBLANK` | `VDP_InterruptHandler()` e `VDP_HBlankHandler()` |
| `V9990` | `V9_InterruptVBlank()`, `V9_InterruptHBlank()`, `V9_InterruptCommand()` |
| `ALL` | `VDP_InterruptHandler()`, para toda interrupção; ela descobre a origem |

`game/state` já define `VDP_InterruptHandler()`: com ele, use
`Game_SetVSyncCallback()`.

| `RAMISR` | A rotina é |
|---|---|
| `RAMISR_NONE` | a da BIOS, ou a da ROM `_ISR` |
| `RAMISR_PAGE0` | copiada para a RAM, que substitui a BIOS na página 0 |
| `RAMISR_SEGMENT0` | o mesmo, mais quase 16 KB de um segmento copiados para a página 0, do fonte `NAME_p0.c` (ROMs com mapper) |
| `RAMISR_PAGE3` | na página 3, no modo de interrupção 2; as variáveis começam em 0xC1C4 |

`RAMISR_PAGE0` e `RAMISR_SEGMENT0` precisam de 64 KB de RAM. Quando a BIOS não
está na página 0, **não chame rotinas da BIOS diretamente**; os módulos diretos
do engine (`vdp`, `input`, `psg`) continuam funcionando.

### Regras de uma função de interrupção

* Seja curta: envie os registradores de som, incremente um contador.
* Não acesse a VRAM nem chame `VDP_CommandWait()` nela, a não ser que o programa
  principal proteja os seus acessos. O padrão da biblioteca
  (`VDP_ISR_SAFE_DEFAULT`) protege só as escritas de registrador;
  `VDP_ISR_SAFE_ALL` protege tudo e é mais lento.
* Restaure o que mudar: o segmento de um banco, o registrador de status R#15 (de
  volta a 0).
* Um hook em assembly puro precisa preservar AF, BC, DE, HL, IX e IY.
* Não religue as interrupções dentro dela.

## Mappers de ROM

Uma ROM com mapper é dividida em *segmentos* numerados. O Z80 vê alguns por vez,
através de *bancos* em endereços fixos:

| Mapper | Banco 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| ASCII-8, Konami, Konami SCC, Yamanooto, Popolon | 0x4000 | 0x6000 | 0x8000 | 0xA000 |
| ASCII-16, ASCII16-X | 0x4000 | 0x8000 | | |
| NEO-16 | 0x0000 | 0x4000 | 0x8000 | |

O NEO-8 tem seis, de 0x0000 a 0xA000. O banco 0 do Konami (sem SCC) é fixo no
segmento 0.

No boot os primeiros segmentos estão no lugar (0 a 3, ou 0 e 1), com o programa
principal: no máximo 32 KB. Os demais segmentos são seus.

```make
TARGET   = ROM_ASCII8
ROMSIZE  = 128        # KB
MAINSEGS = 3          # o programa principal se limita aos segmentos 0-2 ...
RAWFILES = 5:content/tiles.plt
```

```c
#include "rom_mapper.h"

#define LEVEL_BANK	3			// 0xA000-0xBFFF

extern const u8 g_Level1[];		// em mygame_s4_b3.c

void LoadLevel(u8 segment, const u8* data)
{
	u8 prev = GET_BANK_SEGMENT(LEVEL_BANK);
	SET_BANK_SEGMENT(LEVEL_BANK, segment);
	Mem_Copy(data, g_LevelMap, sizeof(g_LevelMap));
	SET_BANK_SEGMENT(LEVEL_BANK, prev);
}

LoadLevel(4, g_Level1);
```

* **Reserve o banco que você troca.** O linker preenche todos os bancos com o
  programa principal. `MAINSEGS = 3` deixa livre o banco 3 no ASCII-8;
  `MAINSEGS = 1`, o banco 1 no ASCII-16. Sem isso, um programa que cresce um dia
  está executando no banco que é trocado, e trava.
* **Código num segmento** funciona igual: uma macro seleciona o segmento, chama a
  função e restaura o anterior. Esse código pode chamar o programa principal, mas
  não outro segmento do mesmo banco. O exemplo é o `s_mapper`.
* O compilador não confere se o segmento está selecionado. Guarde o número junto
  do nome.
* Uma interrupção que muda um banco precisa restaurá-lo.
* O nome do fonte dá o lugar: `NAME_s4_b3.c` é segmento 4, banco 3. `SEGMENTS`
  muda a base (`segment/mygame`). Os segmentos do programa principal (0 até antes
  de `MAINSEGS`) não devem ter fonte.

Sugestão de uso, ASCII-8, 128 KB: segmentos 0–2 para o programa, 3–5 para
gráficos, 6–8 para fases, 9 em diante para música, todos pelo banco 3.

## Bibliotecas

O SDK (`build/msxgl` ou `PREFIX/lib/msxgl`) não tem os fontes do engine:

```
include/        cabeçalhos, fontes de letra e tabelas
config/         msxgl_config.h, as opções com que as bibliotecas foram montadas
lib/<máquina>/  as bibliotecas
crt0/           fontes do início; cada projeto monta o seu
target/         formatos de programa
msxgl.mk        regras dos projetos
dos/            arquivos do MSX-DOS para os discos
templates/      template, template_msx2
```

O engine é compilado uma vez para cada caso em que o seu código muda:

| Biblioteca | Conteúdo |
|---|---|
| `libmsxgl.a` | módulos iguais em todo formato |
| `libmsxgl-<classe>.a` | os 7 módulos que dependem do formato: `bios`, `dos`, `game/state`, `input_manager`, `tool/file`, `tool/reg`, `vgm/vgm_player`. Classes: `rom`, `romisr`, `bin`, `dos0`, `dos1`, `dos2` |
| `libmsxgl-<módulo>.a` | módulos com as mesmas funções de outro, como `input` e `keyboard`; ligados quando estão em `MODULES` |
| `libmsxgl-<módulo>-sign.a` | `clock`, `device/pac` e `tool/disk_save`, com `APPSIGN = 1` |

| `MACHINE` | Biblioteca |
|---|---|
| `1` | `1` |
| `12` | `12` |
| `2`, `2K` | `2` |
| `122P` | `122P` |
| `2P`, `22P`, `TR`, `0`, `2PP`, `TRP`, `3` | `2P` |

O linker tira delas só o que o programa usa.
