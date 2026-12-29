# Audio

*[Português](../pt-BR/audio.md)* · [Index](README.md)

## Chips

| Chip | Module | Channels | Where |
|---|---|---|---|
| PSG (AY-3-8910) | `psg` | 3 tone, 1 noise | every MSX |
| Konami SCC | `scc` | 5 wavetable | cartridge |
| MSX-Music (YM2413) | `msx-music` | 9 FM | FM-PAC, some MSX2+ |
| MSX-Audio (Y8950) | `msx-audio` | 9 FM, ADPCM | cartridge |

Only the PSG is everywhere. Detect the others: `SCC_Initialize()`,
`MSXMusic_Detect()`, `MSXAudio_Detect()`.

## Choosing a player

| Module | Source | Chips | Effects |
|---|---|---|---|
| `arkos/akg_player` | Arkos Tracker II | PSG | included |
| `arkos/akm_player` | Arkos Tracker II | PSG, smaller data | included |
| `arkos/aky_player`, `aky_6ch_player`, `aky_darky_player` | Arkos Tracker II | PSG, two PSGs, Darky | none |
| `pt3/pt3_player` | Vortex Tracker II | PSG | with `ayfx` |
| `trilo/trilo_scc_player` | Trilo Tracker | SCC and PSG | included |
| `wyz/wyz_player`, `wyz/wyz_player2` | WYZ Tracker | PSG | included |
| `ndp/ndp_player` | NDP | PSG | included |
| `vgm/vgm_player` | VGM recordings | PSG, SCC, FM | none |
| `vgm/lvgm_player` | lVGM, a lighter VGM | PSG, SCC, FM | none |
| `ayfx/ayfx_player` | ayFX Editor | PSG | effects only |
| `pcm/pcmenc`, `pcm/pcmplay` | samples | PSG | blocks the CPU |

For a first game: PT3 with ayFX, or Arkos AKG. VGM records every register
write, so its data are large. A PCM sample stops the game while it plays: keep
it for titles and transitions.

## Music and effects together

Everything runs once per frame. Prepare the registers in a buffer, and send
them first at the next interrupt: the tempo stays steady whatever the decoding
takes.

```make
MODULES = system bios vdp print input memory pt3/pt3_player ayfx/ayfx_player
```

```c
#include "pt3/pt3_player.h"
#include "ayfx/ayfx_player.h"
#include "pt3/pt3_notetable2.h"
#include "content/music.h"          // const unsigned char g_Music[]
#include "content/effects.h"        // const unsigned char g_Effects[]

void VBlankHook()
{
	PT3_UpdatePSG();		// send the registers prepared last frame
	PT3_Decode();			// next music frame, into the buffer
	ayFX_Update();			// the effect, over the music, in the same buffer
}

void Audio_Initialize()
{
	PT3_Init();
	PT3_SetNoteTable(PT3_NT2);
	PT3_SetLoop(TRUE);
	PT3_InitSong(g_Music);
	ayFX_InitBank((void*)g_Effects);
	ayFX_SetChannel(PSG_CHANNEL_C);
	PT3_Resume();
}

ayFX_PlayBank(id, priority);        // 0 is the highest priority, 15 the lowest
```

Install the function with `BIOS_SetHookCallback(H_TIMI, VBlankHook)`, or with
`Game_SetVSyncCallback(VBlankHook)` when you use `game/state`.

* **PT3 data**: the library has `PT3_SKIP_HEADER`, so remove the first 100
  bytes of the file, or pass its address plus 100. Use the note table the song
  was made with (`pt3_notetable0.h` to `3.h`).
* **ayFX buffer**: the library writes into the PT3 player's buffer
  (`AYFX_BUFFER_PT3`). To use ayFX without PT3, build the engine with
  `AYFX_BUFFER=AYFX_BUFFER_DEFAULT` and call `PSG_Apply()`. See
  [engine options](build-system.md#engine-options).
* Leave the least important voice on the channel of the effects.

## Arkos Tracker

```c
AKG_SetEventCallback(OnEvent);      // required before the first update
AKG_Play(0, (const void*)MUSIC_ADDR);
u8 count = AKG_InitSFX((const void*)SFX_ADDR);
// each frame
AKG_Update();
AKG_PlaySFX(1, 2, 0);               // effect 1, channel 2, full volume
```

The data contain absolute addresses: export the song for the address where it
will be, and put it exactly there. A segment of a mapped ROM is the simplest
place ([mappers](architecture.md#rom-mappers)). The player keeps its variables
at a fixed address, `ARKOS_BUFFER_ADDR`: 0xC100 on MSX1 and 0xF000 on the
others. Check in the `.map` file that your variables do not reach it.

Effects are numbered from 1 in the tracker; see `ARKOS_SFX_START_IDX`.

## Trilo Tracker (SCC)

```c
TriloSCC_Initialize();
TriloSCC_SetFrequency(Sys_Is50Hz() ? TRILO_50HZ : TRILO_60HZ);
TriloSCC_SetToneTable(g_PSG_A445_Konami);
TriloSCC_LoadMusic(g_Song);
// each frame
TriloSCC_Apply();                   // send
TriloSCC_Update();                  // prepare the next
```

With `TARGET = ROM_KONAMI_SCC` the chip is in your own cartridge. The full
example is `s_trilo`.

## VGM and lVGM

`VGM_Pause` and `LVGM_Pause` silence the chips and `VGM_Resume` and
`LVGM_Resume` continue where the music was. After `VGM_Stop` or `LVGM_Stop`,
resume starts the music from the beginning.

The lVGM notification callback returns `TRUE` to go on, or `FALSE` when it has
changed the playback pointer with `LVGM_SetPointer`. See `s_lvgm`.

## Direct PSG

For simple effects without a player:

```c
void SFX_Jump()
{
	PSG_SetTone(PSG_CHANNEL_A, 200);        // period: larger is lower
	PSG_SetVolume(PSG_CHANNEL_A, 12);       // 0 to 15
	PSG_EnableTone(PSG_CHANNEL_A, TRUE);
}
```

With `PSG_USE_NOTES=TRUE`, `PSG_SetNote(PSG_CHANNEL_A, NOTE_A, 3)` sets the period
from a note and an octave (0 to 7); this one is the A at 440 Hz. Example: `s_psg`.
This option changes the engine: see [engine options](build-system.md#engine-options).

The library works in indirect mode (`PSG_INDIRECT`): these functions change a
buffer, and **nothing is heard until `PSG_Apply()`**, once per frame. A period
is 111861 divided by the frequency in Hz: 254 for A4 (440 Hz).

## Music data in a mapped ROM

If the player reads data from a bank, the interrupt must select the segment of
the music and restore the previous one:

```c
void VBlankHook()
{
	u8 prev = GET_BANK_SEGMENT(3);
	SET_BANK_SEGMENT(3, MUSIC_SEGMENT);
	AKG_Update();
	SET_BANK_SEGMENT(3, prev);
}
```

## 50 and 60 Hz

A player advances one step per call, so a song made for 50 Hz is 20% faster at
60 Hz. With `Game_SetVSyncCallback()` and the default options the call happens
50 times per second everywhere. With your own hook, skip one call in six when
`Sys_Is60Hz()`. The VGM and Trilo players take the frequency into account.

## Silence

Stop the sound when leaving or pausing: `PSG_Mute()`, `PT3_Pause()`,
`AKG_Stop()`, `ayFX_Mute()`, `TriloSCC_Pause()`.
