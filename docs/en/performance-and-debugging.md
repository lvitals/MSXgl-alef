# Performance and debugging

*[Português](../pt-BR/performance-and-debugging.md)* · [Index](README.md)

## The frame budget

The Z80 runs at 3.58 MHz; a scanline lasts 228 cycles.

| | 60 Hz | 50 Hz |
|---|---|---|
| lines per frame | 262 | 313 |
| cycles per frame | 59,736 | 71,364 |
| V-blank, 192-line screen | 70 lines, about 16,000 cycles | 121 lines, about 27,600 |
| V-blank, 212-line screen | 50 lines, about 11,400 cycles | 101 lines, about 23,000 |

A Z80 instruction takes 5 to 24 cycles on the MSX. So a 60 Hz frame is some
6,000 instructions, for everything.

Examples measured in the samples:

| Work | Cost |
|---|---|
| animation, movement and collision of one pawn | about 100 lines |
| sending a prepared sprite table | 6 to 8 lines |
| layout of a 32×20 window, sent from RAM | about 2.5 lines per row |

Hence the order used by the samples: send first, compute afterwards.

## Measuring

**With the border color**, on any machine or emulator:

```c
VDP_SetColor(COLOR_LIGHT_RED);
UpdateEnemies();
VDP_SetColor(COLOR_BLACK);
```

The height of the red band is the cost, in lines.

**Counting lost frames**: compare the interrupt counter at the start of two
iterations. A difference above 1 is a lost frame.

**With the emulator**: openMSX and others show the cycles and the VRAM. The
profiling macros of `debug.h` (`PROFILE_TOOL`) feed openMSX scripts.

A picture that is right at the end of a frame may have been written at the
wrong time. To find a flicker, look at the line in which each write takes place,
not only at the VRAM.

## Making it faster

1. **Do less per frame.** Update distant enemies every second frame; redraw the
   score only when it changes; spread long work over frames.
2. **Send in blocks.** One `VDP_WriteVRAM()` of 128 bytes is far cheaper than 32
   calls.
3. **Precompute** in tables: trajectories, multiplications, line addresses.
4. **Use `u8`.** 16-bit operations cost at least twice as much, 32-bit ones far
   more. Avoid `*`, `/` and `%` by anything but powers of two.
5. **Avoid the multiplication hidden in an index.** Structures with a size of 8,
   16 or 32, or a pointer that advances.
6. **Global or `static` variables** are often faster than many locals.
7. **Few parameters**: each goes through the stack.
8. `OPTIM = SPEED` for the code that runs every frame.
9. **Assembly last**, in the loop that the measurement points to.

## Debugging with gdb

```sh
make clean
make DEBUG=1 debug
```

fMSX (a version with `-debugger`) starts with gdb attached:

```
break mygame.c:42
continue
next, step, finish, bt
print g_Player
print (u8)g_Sum
x/32xb 0xC000
info registers
```

`DEBUG=1` writes `build/NAME.elf` with symbols and lines; the program itself is
the same. The installed libraries have no line information; the debugger shows
their assembly.

## Traces without a debugger

* **On the screen**: `Print_DrawFormat()` on a line kept free.
* **On the printer**: `device/printer` sends text to an emulated printer,
  which many emulators write to a file. The screen is not touched.
* **`debug.h`**: `DEBUG_LOG`, `DEBUG_PRINT`, `DEBUG_ASSERT`, `DEBUG_BREAK` for
  Emulicious and openMSX, chosen by `DEBUG_TOOL` with the `debug` module built
  through `LIBSRC`. With the default they produce no code.
* **The map**: `build/NAME.map` gives the address of each symbol, for memory
  viewers and breakpoints of any emulator.

## Automated tests

With an fMSX that has these options, a ROM can be checked without a window:

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
fmsx -nosync -frames 600 -keys ... -dumpscreen ... build/mygame.rom
```

Make the program deterministic: fixed random seed, scripted keys.
`projects/tests/video_frequency` is an example: it displays the frequency
policy, the effective frequency, the register and the counters. `make matrix`
builds it for each policy and machine.

## Troubleshooting

### Build

| Symptom | Cause |
|---|---|
| `target/ROM_32K.mk`: no such file | the SDK is not installed or `MSXGL` is wrong; run `make` at the root |
| `msxtool: not found` | `MSXBIN` is wrong, or has no final `/` |
| undefined symbol from the engine | the module is missing from `MODULES`, or the option that enables the function is off |
| does not fit | see [Build system](build-system.md#when-the-program-does-not-fit) |
| a change has no effect | headers and segments are not followed; `make clean` |
| `VDP_INIT_50HZ ... is obsolete` | use `VIDEO_FREQ` |

### Running

| Symptom | Likely cause |
|---|---|
| a mapped ROM hangs at boot | the emulator guessed another mapper; select it |
| it crashes when the program grows | the switched bank holds program code: set `MAINSEGS`; or the variables reach the stack |
| it crashes only with a disk drive | less free RAM ([RAM](architecture.md#ram)) |
| it hangs at `Halt()` or the V-blank wait | interrupts off, or `VDP_EnableVBlank(TRUE)` missing |
| the wait never ends, although the interrupt runs | the variable is not `volatile` |
| sprites flicker or are cut | the table is written during the display: commit first |
| sprites missing on a line | more than 4 (mode 1) or 8 (mode 2) per line |
| random tiles or colors on the screen | an interrupt between two VDP accesses |
| garbage when changing the mode | use `VDP_SetModeHidden()` |
| no sound | `PSG_Apply()` or the player's update missing |
| music faster at 60 Hz | see [50 and 60 Hz](audio.md#50-and-60-hz) |
| uneven movement in the emulator only | 50 Hz shown on a 60 Hz monitor repeats frames; compare with a 60 Hz machine |
| `VIDEO_FREQ` has no effect | MSX1, or an emulator that ignores register 9 |
| the pawn falls through the floor (MSX2) | `Pawn_SetTileMap()` missing |

Test in two emulators. Their line interrupts differ: fMSX raises it two lines
after the value of R#19, openMSX on the line itself. Code that depends on one
exact line works in only one of them.
