# Samples

*[Português](../pt-BR/samples.md)* · [Index](README.md)

Each sample is `projects/samples/s_<name>.c`, with its Makefile variables in
`s_<name>.mk`. The output is `build/<sample>/<sample>` with the extension of
its format.

```sh
make                                  # at the root, once: the SDK
cd projects/samples
make s_game                           # one
make                                  # all
make SAMPLE=s_game TARGET=DOS1 BUILD=build/s_game_DOS1 all    # another format
make content                          # regenerates the images from datasrc/
```

Good starting points:

| To learn | See |
|---|---|
| the minimum | `s_hello` |
| the structure of a game | `s_game` |
| scrolling and synchronization | `s_scroll` |
| double buffer in bitmap modes | `s_swsprt` |
| large ROMs | `s_mapper`, `s_arkos` |
| music and effects | `s_ayfx`, `s_arkos`, `s_aky`, `s_trilo` |
| menus, texts, saves | `s_menu`, `s_loc`, `s_save` |

| Sample | Shows | Machine | Format |
|---|---|---|---|
| `s_aky` | Arkos AKY players (3, 6, 9 and 12 channels) with sound effects | MSX1 | `ROM_ASCII8` |
| `s_arkos` | Arkos Tracker II players (AKG, AKM, AKY, 6-channel AKY, Darky) | MSX1 | `ROM_ASCII8` |
| `s_ayfx` | ayFX sound effects over PT3 music | MSX2 | `ROM_32K` |
| `s_bios` | BIOS calls | MSX1 | `ROM_32K` |
| `s_cine` | cinematic: text, sprite, music, fade and a video in segments (`mgc`) | MSX2 | `ROM_ASCII8` |
| `s_clock` | real-time clock | MSX2 | `ROM_32K` |
| `s_crypt` | encoding and decoding data | MSX1 | `ROM_32K` |
| `s_dos` | MSX-DOS program: files on the disk | MSX2+ | `DOS1` |
| `s_dos0` | program that boots from the disk, without MSX-DOS | MSX2 | `DOS0` |
| `s_dos2` | MSX-DOS 2 functions | MSX2 | `DOS2` |
| `s_dosmap` | ROM mapper emulated in the RAM mapper of MSX-DOS 2 | MSX1 | `DOS2_MAPPER` |
| `s_draw` | lines, boxes and circles | MSX2 | `ROM_32K` |
| `s_drv` | driver as a raw binary | MSX1 | `RAW` |
| `s_game` | game module: states, main loop, a character with physics | MSX1 | `ROM_32K` |
| `s_gm3` | multi-directional scrolling in SCREEN 4 | MSX2 | `ROM_32K` |
| `s_hello` | "Hello world" in text mode | MSX1 | `ROM_32K` |
| `s_jmega` | Mega Drive joypad (JoyMega) | MSX1 | `ROM_32K` |
| `s_joystk` | joystick | MSX1 | `ROM_32K` |
| `s_keybrd` | keyboard | MSX1 | `ROM_32K` |
| `s_image` | PNG made by `msximg` for SCREEN 2, 3, 5 and 12, packed with ZX0 and in segments | MSX2+ | `ROM_ASCII16` |
| `s_lgun` | light guns, with the calibration of the Phenix (K) | MSX2 | `ROM_48K_ISR` |
| `s_loc` | texts in several languages | MSX1 | `ROM_32K` |
| `s_lpt` | printer | MSX1 | `ROM_32K` |
| `s_lvgm` | lVGM player under MSX-DOS 2 | MSX1 | `DOS2` |
| `s_mapper` | ASCII-8 mapper: segments, and code in another bank | MSX1 | `ROM_ASCII8` |
| `s_math` | random numbers and curves | MSX2 | `ROM_32K` |
| `s_menu` | menu module | MSX1 | `ROM_32K` |
| `s_mouse` | mouse | MSX1 | `ROM_32K` |
| `s_ndp` | NDP player | MSX1 | `ROM_32K` |
| `s_neomap` | NEO-8 mapper: segments above 256 | MSX1 | `ROM_NEO8` |
| `s_ntap` | Ninja Tap (several joysticks) | MSX1 | `ROM_32K` |
| `s_onet` | ObsoNET network card | MSX1 | `ROM_16K_P2` |
| `s_pac` | PAC cartridge memory | MSX1 | `ROM_32K` |
| `s_paddle` | paddle | MSX1 | `ROM_48K_ISR` |
| `s_pcmenc` | PCM-Encoder: samples on the PSG | MSX1 | `ROM_32K` |
| `s_pcmplay` | PCM player | MSX1 | `ROM_32K` |
| `s_print` | text: fonts, modes, effects | MSX2 | `ROM_32K` |
| `s_psg` | PSG registers and notes | MSX1 | `ROM_32K` |
| `s_pt3` | PT3 player (Vortex Tracker) | MSX2 | `ROM_32K` |
| `s_qrcode` | QR code generator | MSX2 | `ROM_32K` |
| `s_qrtiny` | QR code generator, small version | MSX2 | `ROM_32K` |
| `s_save` | saving data: disk, PAC | MSX1 | `ROM_32K` |
| `s_scroll` | scrolling with sprites and a shadow table | MSX2 | `ROM_32K` |
| `s_sm1` | sprites, mode 1 | MSX1 | `ROM_32K` |
| `s_sprite` | sprites, mode 2 | MSX2 | `ROM_32K` |
| `s_sprtfx` | sprite effects: rotate, flip, crop, mask | MSX2 | `ROM_32K` |
| `s_swsprt` | software sprites with two pages | MSX2 | `ROM_ASCII8` |
| `s_swtile` | software tiles | MSX2 | `ROM_32K` |
| `s_sys` | slots and machine information | MSX1 | `ROM_32K` |
| `s_text` | text modes, text frame and box styles | MSX2 | `ROM_32K` |
| `s_trilo` | Trilo Tracker player (SCC) | MSX1 | `ROM_KONAMI_SCC` |
| `s_usr` | USR routine for BASIC (Ninja Tap) | MSX1 | `BIN_USR` |
| `s_v9990` | V9990 (Graphics 9000) | MSX1 | `ROM_32K` |
| `s_vdpcmd` | VDP commands | MSX2 | `ROM_32K` |
| `s_vgm` | VGM player (PSG, SCC, MSX-Music, MSX-Audio) | MSX1 | `ROM_ASCII16` |
| `s_vgmfm` | VGM player with the Moonsound and Makoto cartridges | MSX1 | `ROM_ASCII16` |
| `s_video` | video made by `msximg`, with the double buffer (`mgv`) | MSX2 | `ROM_ASCII16` |
| `s_wavegm` | WaveGame | MSX1 | `ROM_32K` |
| `s_wyz` | WYZ player | MSX1 | `ROM_32K` |
| `s_wyz2` | WYZ player 2 | MSX1 | `ROM_32K` |
| `s_zip` | decompression: Bitbuster, Bitbuster 2, LZ48, Pletter, ZX0, RLEp, RLE0, RLE4, RLE8; to RAM (space) or to VRAM (return) | MSX2 | `DOS1` |

`s_game` is also built as `BIN_DISK`, `BIN_TAPE`, `DOS0`, `DOS1` and `DOS2`, in
`build/s_game_<format>/`. For the mapper options of the emulator, see
[Getting started](getting-started.md#running).

## Other projects

| Project | Contents |
|---|---|
| `projects/template` | starting point for MSX1 |
| `projects/template_msx2` | the same for MSX2 |
| `projects/targets` | one program in every format and mapper size, with boot and interrupt options |
| `projects/tests/video_frequency` | diagnosis of `VIDEO_FREQ` |
| `projects/tests/regression` | automated tests of the engine, OK or FAIL on the screen; two variants of the options |
| `projects/tests/features` | the same for the features added after MSXgl 1.5.3 |
| `projects/tests/compress` | the unpackers, to RAM and to VRAM, with the limits of 16 and 64 KB; eighteen variants: formats, data of `msxzip` or of the original packers, and MSX1 or MSX2 |
| `projects/tests/mapper` | 16-bit mappers: segments above 255 and `set_bank` |
| `projects/tests/sound` | several PSG, sound chips, VGM and lVGM players; six variants of the options. The tests of a chip that is not there show SKIP |
| `projects/tests/device` | light guns, with their signals and a slow display simulated; V9990 addresses, with a GFX9000 |
| `projects/tests/library` | a library of your own (`TARGET = LIB`) and a program that links it |
| `projects/tests/movie` | the video and cinematic players, with the frames, the segments and the music simulated; two variants: single and double buffer |
| `projects/tests/jsx` | JSX and JSX-C controllers, simulated by the openMSX script `jsx.tcl`; without it the tests show SKIP |
| `projects/tests/dos` | `File_Copy` with MSX-DOS 2, including the errors: no source, no destination and disk full |
