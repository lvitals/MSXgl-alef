# Engine development

*[Português](../pt-BR/engine-development.md)* · [Index](README.md)

For those who change the engine, write assembly or port code to it.

## Rules

* C99 and the GNU extensions of
  [`alefc`](https://github.com/lvitals/alef): `__asm__`, `__attribute__`.
  Nothing specific to other Z80 compilers.
* The build uses only Makefiles, `sh`, `alefc` and the C tools of `tools/`. No
  scripts in other languages.
* A project stays independent: copied elsewhere, it builds with an installed
  SDK.
* A correction must follow what the hardware does, not one emulator. Check it
  in two, at 50 and 60 Hz.
* Each output goes to `build/`.

## Calling convention

* Every argument is on the stack, in one 16-bit word each. On entry the first is
  at `SP+2`, the second at `SP+4`...
* The result is in `HL`; an 8-bit one is extended to 16 bits.
* The caller removes the arguments.
* A function may change `AF`, `BC`, `DE`, `HL` and `IY`. It must preserve `IX`
  and the stack.
* C names have no prefix: `main` in C is `main` in assembly.

## Assembly

A whole function, with `__NAKED`: no prologue, so it reads its arguments and
returns by itself.

```c
// u8 Add(u8 a, u8 b)
__NAKED u8 Add(u8 a, u8 b)
{
	__asm
		ld hl,2
		add hl,sp
		ld a,(hl)		// a
		inc hl
		inc hl
		add a,(hl)		// b
		ld l,a
		ld h,0
		ret
	__endasm;
}
```

A fragment with operands, as in GCC:

```c
inline void Port_Out(u8 value) { __asm__ volatile("out (0x99),a" : : "a"(value)); }
```

`system_port.h` has `Port_Write(port, value)` and `Port_Read(port)`.

`.asm` files go through the C preprocessor, so `#include`, `#define` and `#if`
work. The syntax is Zilog's with GNU directives: `.globl`, `.db`, `.dw`, `.ds`,
`.macro`/`.endm`, `.include`, `.incbin`. In a header that an `.asm` includes,
hide the C with `#if !defined(__ASSEMBLER__)`.

Variables at a fixed address: `(*(volatile u8*)(0xF3E9))`.

## The VDP and interrupts

The VDP receives an address or a register in two writes to port 0x99. An
interrupt between them that touches that port corrupts the sequence. Protect
each pair with `di`/`ei`, or with the macros used in `vdp.c`. Inside an
interrupt, do not call what re-enables interrupts, such as
`VDP_CommandWait()`.

## Adding a module

1. `engine/src/mymodule.h` and `.c`, with an optional `.asm` of the same name.
2. Its options, with their defaults, in `engine/config/msxgl_config.h`.
3. Its name in `MODULES` of `engine/lib.mk`. Put it also in:
   * `CLASSMODULES` if its code depends on `TARGET`;
   * `OWNMODULES` if it defines functions that another module has: two libraries
     linked together must not share a symbol;
   * `SIGNMODULES` if it depends on the application signature.
4. A sample in `projects/samples`: `s_<name>.c`, `s_<name>.mk` and the name in
   `SAMPLES`.
5. A line in the [module reference](module-reference.md), in both languages.

Then `make && make projects`: it must finish without errors or warnings.

## Adding a program format

A file in `engine/target/`:

| Variable | Meaning |
|---|---|
| `TARGETNAME` | the `TARGET_<name>` of `config_option.h` |
| `LIBCLASS` | program class: `rom romisr bin dos0 dos1 dos2` |
| `CRT0`, `EXT` | startup source, extension |
| `ORG`, `RAM`, `FILL` | code address, variables address, segment or ROM size |
| `PAGES` | first and last page of a plain ROM |
| `MAPPER`, `SEGS`, `BANKS`, `ISRSEG`, `PAGE0SEG` | mapped ROMs |
| `SIGNTEXT`, `FORCESIGN`, `HASISR`, `DOSISR`, `DISK` | signature, interrupt, disk |

## Porting code from the original MSXgl

The API is the same, and most C code compiles as is. What changes:

| Original | Here |
|---|---|
| `msxgl_config.h` in each project | `OPTIONS`, and the common `config/msxgl_config.h` |
| `project_config.js` | the `Makefile` variables |
| `__naked`, `__sdcccall`, `__z88dk_*` | `__NAKED`, arguments on the stack |
| `__sfr __at(0x99) port` | `Port_Write()`, `Port_Read()` |
| `__at(ADDR) u8 var` | a pointer to the fixed address |
| data placed with `__at` in a segment | segment sources or `RAWFILES` |
| `__banked` | select the segment, call, restore (`s_mapper`) |
| `_name` in assembly | `name` |
| a structure given where a pointer is expected | `&structure` |

Assembly routines must be rewritten for the calling convention above. Structures
are not padded.

Additions of this port:

* `VDP_SetModeHidden()`;
* `Pawn_PrepareDraw()`, `Pawn_CommitDraw()`, `Pawn_LoadShapes()` and
  `Pawn_SetColorShade()`;
* `Scroll_Prepare()`, `Scroll_PrepareSAT()` and `Scroll_UpdateWithSAT()`;
* `VIDEO_FREQ`;
* `Game_WaitVSync()` always waits for a new frame.

Not available: a target that produces a user library (`LIB`), and the options of
the original build script that concern only its compiler or emulators.
