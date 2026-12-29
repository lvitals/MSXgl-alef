# MSXgl-alef

*[Read in English](README.md)*

**MSXgl-alef** é a [MSXgl](https://github.com/aoineko-fr/MSXgl), a biblioteca
de jogos em C para computadores MSX de Guillaume "Aoineko" Blanchard, portada
para o [toolchain Alef](https://github.com/lvitals/alef) (`alefc`). Atende MSX1,
MSX2, MSX2+ e turbo R, e gera cartuchos, programas MSX-DOS, binários do BASIC e
imagens de disco.

* **Tudo que um jogo precisa**: vídeo, sprites, tiles, scroll, entrada, música
  e efeitos sonoros, compressão, menus, máquinas de estados, gravação,
  localização.
* **Build pequeno**: só `make` e `alefc`. Um projeto é um `Makefile` com poucas
  variáveis e os seus fontes.
* **C padrão**: C99 com extensões GNU, incluindo assembly inline.
* **Bibliotecas pré-compiladas** por máquina, instaladas junto do compilador.
* **56 samples** e dois modelos de projeto.

## Início rápido

Requisitos: um sistema POSIX, GNU `make` e o
[`alefc`](https://github.com/lvitals/alef), instalado com o
`sudo make install` dele.

```sh
make -j4                  # o SDK, em build/msxgl
sudo make install         # no prefixo do alefc em uso

cp -r projects/template ~/meujogo
cd ~/meujogo
make                      # build/template.rom
make run                  # roda no fMSX, se o fmsx estiver no PATH
```

`build/template.rom` é um cartucho de 32 KB: roda em qualquer emulador de MSX ou
cartucho flash. Para trabalhar sem instalar, veja
[Primeiros passos](docs/pt-BR/getting-started.md).

```c
#include "msxgl.h"
#include "font/font_mgl_sample6.h"

void main()
{
	VDP_SetMode(VDP_MODE_SCREEN0);
	VDP_ClearVRAM();
	Print_SetTextFont(g_Font_MGL_Sample6, 1);
	Print_DrawText("Hello MSX!");
	while (1)
		Halt();
}
```

## Documentação

| Guia | Conteúdo |
|---|---|
| [Primeiros passos](docs/pt-BR/getting-started.md) | instalar, primeiro projeto, executar, depurar |
| [Criando um jogo](docs/pt-BR/making-a-game.md) | um jogo completo, estados, laço do quadro, entrada, personagens, física, menus, gravação |
| [Gráficos](docs/pt-BR/graphics.md) | modos de tela, tiles, sprites, scroll, comandos do VDP, texto |
| [Áudio](docs/pt-BR/audio.md) | chips de som, players de música, efeitos |
| [Recursos do jogo](docs/pt-BR/assets.md) | imagens, fontes, compressão, localização, dados na ROM |
| [Arquitetura](docs/pt-BR/architecture.md) | formatos de programa, mapa de memória, boot, interrupções, mappers |
| [Sistema de build](docs/pt-BR/build-system.md) | todas as variáveis do Makefile, opções do engine, bibliotecas, ferramentas |
| [Desempenho e depuração](docs/pt-BR/performance-and-debugging.md) | orçamento do quadro, medição, gdb, solução de problemas |
| [Referência dos módulos](docs/pt-BR/module-reference.md) | cada módulo do engine e o que oferece |
| [Samples](docs/pt-BR/samples.md) | os 56 samples |
| [Desenvolvimento do engine](docs/pt-BR/engine-development.md) | regras do código, convenção de chamada, assembly, portar código |

Tudo existe também [em inglês](docs/en/README.md).

## Repositório

```
engine/src/         a biblioteca: módulos em C, suas partes em assembly, o crt0
engine/config/      msxgl_config.h, as opções da biblioteca
engine/content/     fontes de letra, tabelas, paletas
engine/target/      um .mk por formato de programa
engine/msxgl.mk     as regras de build que um projeto inclui
engine/lib.mk       monta as bibliotecas de uma máquina
tools/              ferramentas do computador em C, e os arquivos do MSX-DOS
projects/           modelos, samples, testes de formato
docs/               a documentação
```

| Comando | Resultado |
|---|---|
| `make -j4` | o SDK em `build/msxgl` |
| `make projects` | os modelos, samples e testes |
| `sudo make install` | o SDK em `PREFIX/lib/msxgl`, as ferramentas em `PREFIX/bin` |
| `sudo make uninstall` | remove-os |
| `make clean` | apaga tudo que foi montado |

## Créditos e licença

A MSXgl é obra de Guillaume "Aoineko" Blanchard e seus colaboradores, sob
[CC BY-SA 4.0](LICENSE.md); este port é distribuído sob a mesma licença. Alguns
players, drivers, fontes, imagens e músicas são de outros autores, creditados
nos próprios arquivos. Confira esses termos antes de incluí-los no seu jogo. Os
arquivos do MSX-DOS em `tools/dos/` pertencem aos seus respectivos donos.
