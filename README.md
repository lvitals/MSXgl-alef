# MSXgl-alef

*[Leia em português](README.pt-BR.md)*

**MSXgl-alef** is [MSXgl](https://github.com/aoineko-fr/MSXgl), the C game
library for MSX computers by Guillaume "Aoineko" Blanchard, ported to the
[Alef toolchain](https://github.com/lvitals/alef) (`alefc`). It covers MSX1,
MSX2, MSX2+ and turbo R, and builds cartridges, MSX-DOS programs, BASIC
binaries and disk images.

* **Everything a game needs**: video, sprites, tiles, scrolling, input, music
  and sound effects, compression, menus, state machines, saves, localization.
* **A small build**: only `make` and `alefc`. A project is one `Makefile` with
  a few variables, plus its sources.
* **Standard C**: C99 with GNU extensions, inline assembly included.
* **Precompiled libraries** per machine, installed next to the compiler.
* **56 samples** and two project templates.

## Quick start

Requirements: a POSIX system, GNU `make` and
[`alefc`](https://github.com/lvitals/alef), installed with its
`sudo make install`.

```sh
make -j4                  # the SDK, in build/msxgl
sudo make install         # into the prefix of the alefc in use

cp -r projects/template ~/mygame
cd ~/mygame
make                      # build/template.rom
make run                  # runs it in fMSX, when fmsx is on the PATH
```

`build/template.rom` is a 32 KB cartridge: any MSX emulator or flash cartridge
runs it. To work without installing, see
[Getting started](docs/en/getting-started.md).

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

## Documentation

| Guide | Contents |
|---|---|
| [Getting started](docs/en/getting-started.md) | install, first project, run, debug |
| [Making a game](docs/en/making-a-game.md) | a complete game, states, frame loop, input, characters, physics, menus, saves |
| [Graphics](docs/en/graphics.md) | screen modes, tiles, sprites, scrolling, VDP commands, text |
| [Audio](docs/en/audio.md) | sound chips, music players, sound effects |
| [Assets](docs/en/assets.md) | images, fonts, compression, localization, data in ROM |
| [Architecture](docs/en/architecture.md) | program formats, memory map, boot, interrupts, ROM mappers |
| [Build system](docs/en/build-system.md) | every Makefile variable, engine options, libraries, tools |
| [Performance and debugging](docs/en/performance-and-debugging.md) | frame budget, measuring, gdb, troubleshooting |
| [Module reference](docs/en/module-reference.md) | every engine module and what it offers |
| [Samples](docs/en/samples.md) | the 56 samples |
| [Engine development](docs/en/engine-development.md) | code rules, calling convention, assembly, porting code |

All of it also exists [in Portuguese](docs/pt-BR/README.md).

## Repository

```
engine/src/         the library: C modules, their assembly parts, the crt0
engine/config/      msxgl_config.h, the options of the library
engine/content/     fonts, tables, palettes
engine/target/      one .mk per program format
engine/msxgl.mk     the build rules a project includes
engine/lib.mk       builds the libraries of one machine
tools/              host tools in C, and the MSX-DOS system files
projects/           templates, samples, format tests
docs/               the documentation
```

| Command | Result |
|---|---|
| `make -j4` | the SDK in `build/msxgl` |
| `make projects` | the templates, samples and tests |
| `sudo make install` | the SDK in `PREFIX/lib/msxgl`, the tools in `PREFIX/bin` |
| `sudo make uninstall` | removes them |
| `make clean` | removes everything built |

## Credits and license

MSXgl is the work of Guillaume "Aoineko" Blanchard and its contributors, under
[CC BY-SA 4.0](LICENSE.md); this port is distributed under the same license.
Some players, drivers, fonts, images and songs come from other authors, who
are credited in the files themselves. Check those terms before shipping them
in your game. The MSX-DOS files in `tools/dos/` belong to their respective
owners.
