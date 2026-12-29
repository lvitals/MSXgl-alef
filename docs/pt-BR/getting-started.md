# Primeiros passos

*[English](../en/getting-started.md)* · [Índice](README.md)

## Requisitos

| Programa | Uso |
|---|---|
| GNU `make`, um shell POSIX | o build |
| [`alefc`](https://github.com/lvitals/alef) | compilador, assembler e linker, para o MSX e para as ferramentas do computador |
| um emulador de MSX | `make run` chama o `fmsx`; qualquer emulador carrega as ROMs |
| `gdb` | só para `make debug` |

Monte e instale o `alefc` a partir do repositório dele, e confira:

```sh
alefc --print-prefix      # por exemplo /usr/local
```

## Instalar o SDK

```sh
make -j4
sudo make install
```

O SDK vai para `PREFIX/lib/msxgl` e as ferramentas (`msxtool`, `msxdsk`,
`msximg`, `msxloc`, `msxzip`) para `PREFIX/bin`. `PREFIX` é onde está instalado o `alefc`
em uso. `DESTDIR` prepara um pacote:

```sh
make install DESTDIR=/tmp/pkg PREFIX=/usr
```

### Sem instalar

Aponte o projeto para o SDK da árvore. `MSXBIN` deve terminar em `/`:

```sh
cd projects/template
make MSXGL=../../build/msxgl MSXBIN=../../build/msxgl/bin/
```

Use `ALEFC=/caminho/alefc` para um compilador fora do `PATH`.

## O primeiro projeto

1. Copie um modelo: `projects/template` (MSX1) ou `projects/template_msx2`. As
   cópias instaladas estão em `PREFIX/lib/msxgl/templates/`.
2. Edite o `Makefile`:

```make
NAME         = mygame
SRCS         = mygame.c
MODULES      = system bios vdp print input memory
MACHINE      = 1
TARGET       = ROM_32K
CHECKVERSION = 1

ALEFC        ?= alefc
ALEFPREFIX   != $(ALEFC) --print-prefix
MSXGL        ?= $(ALEFPREFIX)/lib/msxgl
MSXBIN       ?= $(ALEFPREFIX)/bin/
include $(MSXGL)/msxgl.mk
```

3. Renomeie `template.c` para `mygame.c` e rode `make`.

| Variável | Significado |
|---|---|
| `NAME` | nome do programa; a saída é `build/NAME.rom` (ou `.com`, `.bin`) |
| `SRCS` | os seus arquivos `.c` e `.asm` |
| `MODULES` | os módulos do engine que você usa |
| `MACHINE` | máquina mínima: `1`, `2`, `2P`, `TR`, ou combinações como `12` |
| `TARGET` | formato do programa: `ROM_32K`, `ROM_ASCII8`, `DOS1`... |

As demais estão em [Sistema de build](build-system.md).

## O que o build produz

| Arquivo em `build/` | Conteúdo |
|---|---|
| `NAME.rom` / `.com` / `.bin` | o programa |
| `NAME.dsk` | a imagem de disco (formatos MSX-DOS e BASIC) |
| `NAME.map` | endereço de cada símbolo |
| `layout.mem` | o mapa de memória passado ao linker |
| `NAME_rawdef.h` | posições dos dados de `RAWFILES` |
| `NAME.elf` | símbolos e linhas para o gdb (`DEBUG=1`) |

## Executar

```sh
make run
```

Inicia o `fmsx` com uma máquina compatível com `MACHINE` e `VIDEO_FREQ`. Mude
`FMSX` ou `FMSXFLAGS` se precisar. À mão:

| Programa | Comando do fMSX |
|---|---|
| ROM simples | `fmsx build/mygame.rom` |
| MSX2 | `fmsx -msx2 build/mygame.rom` |
| mapper Konami SCC | `fmsx -rom 2 build/mygame.rom` |
| mapper ASCII8 | `fmsx -rom 4 build/mygame.rom` |
| mapper ASCII16 | `fmsx -rom 5 build/mygame.rom` |
| MSX-DOS ou BASIC | `fmsx -diska build/mygame.dsk` |

Uma ROM com mapper não informa qual mapper usa. Se uma travar no boot, escolha
o mapper explicitamente no emulador.

## Depurar

```sh
make clean
make DEBUG=1 debug
```

Requer um fMSX com a opção `-debugger`. Abre o gdb no programa, com breakpoints
por linha de C. Veja [Desempenho e depuração](performance-and-debugging.md).

## Montar os exemplos

```sh
make projects                                  # todos, na raiz
cd projects/samples && make s_game             # um sample
cd projects/targets && make ROM_48K            # um formato de programa
```

Eles usam o SDK de `build/msxgl`: rode `make` na raiz primeiro. Montar os
samples também regrava `projects/samples/content/loc_data.h` e `sample.drv`. As
mudanças neles são inofensivas.

A seguir: [Criando um jogo](making-a-game.md).
