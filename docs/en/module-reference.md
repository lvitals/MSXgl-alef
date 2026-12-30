# Module reference

*[Português](../pt-BR/module-reference.md)* · [Index](README.md)

The name in the first column goes in `MODULES`. The header has the same path:
`game/pawn` is `#include "game/pawn.h"`. `msxgl.h` already includes `core`,
`system`, `bios`, `vdp`, `draw`, `print`, `input`, `memory`, `math`, `color`,
`clock`, `compress` and `string`. The headers describe every function.

## Core

| Module | Contents | Main functions |
|---|---|---|
| `system` | slots, addresses, machine information | `Sys_GetMSXVersion`, `Sys_Is50Hz`, `Sys_SetPageSlot`, `Halt`, `Peek`, `Poke` |
| `bios` | BIOS routines and hooks | `BIOS_SetHookCallback`, `BIOS_ClearHook`, `BIOS_SetKeyClick`, `BIOS_Exit`, `BIOS_InterSlotRead` |
| `memory` | copy, fill, heap, dynamic allocation | `Mem_Copy(src, dst, n)`, `Mem_Set(value, dst, n)`, `Mem_HeapAlloc`, `Mem_DynamicAlloc` |
| `math` | random numbers, division by 10, bit operations | `Math_GetRandom8`, `Math_GetRandom16`, `Math_SetRandomSeed16`, `Math_Div10` |
| `string` | numbers to text, formatting | `String_FromUInt16ZT`, `String_Format` |
| `clock` | date, time, 6 bytes of saved data (MSX2) | `RTC_GetHour`, `RTC_SaveData`, `RTC_LoadData` |
| `crypt` | data to and from a readable code | `Crypt_SetKey`, `Crypt_Encode`, `Crypt_Decode` |
| `fsm` | state machine with begin, update and end | `FSM_SetState`, `FSM_Update` |
| `localize` | texts in several languages | `Loc_Initialize`, `Loc_SetLanguage`, `Loc_GetText` |
| `debug` | traces and profiling | `DEBUG_LOG`, `DEBUG_BREAK` |

Headers without a module: `core.h` (types `u8`, `i16`..., macros), `color.h`,
`ascii.h`, `fixed_point.h`, `rom_mapper.h` (`SET_BANK_SEGMENT`),
`memory_mapper.h` (RAM mapper), `mutex.h`, `timer.h` (turbo R), `system_port.h`,
`bios_hook.h`, `bios_var.h`, `basic_usr.h`, `extbios.h`.

## Video

| Module | Contents | Main functions |
|---|---|---|
| `vdp` | modes, VRAM, sprites, palette, commands | `VDP_SetMode`, `VDP_WriteVRAM`, `VDP_SetSpriteSM1`, `VDP_CommandHMMM` |
| `print` | text in every mode | `Print_SetTextFont`, `Print_DrawText`, `Print_DrawFormat` |
| `draw` | lines, boxes, circles (bitmap modes) | `Draw_Line`, `Draw_Box`, `Draw_FillBox`, `Draw_Circle` |
| `tile` | tiles in bitmap modes (MSX2) | `Tile_LoadBank`, `Tile_DrawMapChunk`, `Tile_DrawScreen` |
| `scroll` | window over a large map | `Scroll_Initialize`, `Scroll_SetOffsetH`, `Scroll_UpdateWithSAT` |
| `sprite_fx` | crop, flip, mask, rotate shapes | `SpriteFX_FlipHorizontal16`, `SpriteFX_RotateRight16` |
| `v9990` | Graphics 9000 | `V9_SetRegister`, `V9_FillVRAM_CurrentAddr` |
| `msxi/msxi_unpack` | bitmaps cropped or RLE, to VRAM | `MSXi_UnpackToVRAM_*` |
| `mgv/mgv_player` | video player (MSX2) | `MGV_Play`, `MGV_Decode`, `MGV_VBlankHandler` |
| `mgc/mgc_player` | cinematics: text, sprites, palette, music, videos | `MGC_InitializeEx`, `MGC_Update`, `MGC_InterruptHandler` |

## Game

| Module | Contents | Main functions |
|---|---|---|
| `game/state` | main loop, states, synchronization | `Game_Start`, `Game_SetState`, `Game_WaitVSync`, `Game_Exit` |
| `game/pawn` | characters: layers, animation, physics | `Pawn_Initialize`, `Pawn_Update`, `Pawn_CommitDraw` |
| `game/menu` | menu pages | `Menu_Initialize`, `Menu_Display`, `Menu_Update` |
| `game/sequence` | image sequences with clickable areas | `Sequence_Play`, `Sequence_Update` |
| `game/bitfield` | one-bit flags | `BitField_Enable`, `BitField_Get`, `BitField_GetData` |

## Input and devices

| Module | Contents | Main functions |
|---|---|---|
| `input` | keyboard, joystick and mouse together | `Keyboard_Read`, `Joystick_Read`, `Mouse_Read` |
| `keyboard`, `joystick`, `mouse` | each alone, instead of `input` | |
| `input_manager` | clicks, holds, double clicks | `IPM_Initialize`, `IPM_Update`, `IPM_RegisterEvent` |
| `device/joymega` | Mega Drive pads | `JoyMega_Read3`, `JoyMega_Read6` |
| `device/ninjatap` | up to 8 players | `NTap_Update`, `NTap_IsPressed` |
| `device/paddle` | paddle | `Paddle_Update`, `Paddle_GetAngle` |
| `device/lightgun` | light guns: ASCII, Gun-Stick, Phenix | `LightGun_Read`, `LightGun_Phenix_Update`, `LightGun_Phenix_Calibrate` |
| `device/jsx` | analog controllers | `JSX_Detect`, `JSX_Read` |
| `device/msx-hid` | device identification | `HID_Detect` |
| `device/printer` | printer | `Printer_SendString` |
| `device/pac` | PAC memory | `PAC_Initialize`, `PAC_Write`, `PAC_Read`, `PAC_Check` |

`device/wavegame.h` is a header only, for WaveGame devices.

## Sound

| Module | Contents | Main functions |
|---|---|---|
| `psg` | PSG | `PSG_SetTone`, `PSG_GetTone`, `PSG_SetVolume`, `PSG_Apply`, `PSG_Mute` |
| `scc` | Konami SCC | `SCC_Initialize`, `SCC_LoadWaveform`, `SCC_SetFrequency` |
| `msx-music`, `msx-audio` | FM | `..._Detect`, `..._SetRegister`, `..._Mute`, `MSXAudio_ADPCMLoad` |
| `audio/opl4` | Moonsound (OPL2/3/4) | `OPL4_Initialize`, `OPL4_SetWaveRegister`, `OPL4_WaveLoad`, `OPL4_Mute` |
| `audio/opna` | Makoto (OPN, OPNA) | `OPNA_Initialize`, `OPNA_SetRegister`, `OPNA_ADPCMPlay`, `OPNA_Mute` |
| `arkos/akg_player` | Arkos, general | `AKG_Play`, `AKG_Update`, `AKG_PlaySFX` |
| `arkos/akm_player` | Arkos, small | `AKM_Play`, `AKM_Update`, `AKM_PlaySFX` |
| `arkos/aky_player`, `arkos/aky_6ch_player`, `arkos/aky_9ch_player`, `arkos/aky_12ch_player`, `arkos/aky_darky_player` | Arkos, fast | `AKY_Play`, `AKY_Update`, `AKY_PlaySFX` |
| `ayfx/ayfx_player` | sound effects | `ayFX_InitBank`, `ayFX_PlayBank`, `ayFX_Update` |
| `standalone/ayfx_player` | the same, instead of the former | |
| `pt3/pt3_player` | Vortex Tracker | `PT3_InitSong`, `PT3_Decode`, `PT3_UpdatePSG` |
| `trilo/trilo_scc_player` | Trilo Tracker | `TriloSCC_LoadMusic`, `TriloSCC_Update`, `TriloSFX_Play` |
| `wyz/wyz_player`, `wyz/wyz_player2` | WYZ Tracker (choose one) | `WYZ_Initialize`, `WYZ_Decode` |
| `ndp/ndp_player` | NDP | `NDP_SetMusicData`, `NDP_Play`, `NDP_Update` |
| `vgm/vgm_player`, `vgm/lvgm_player` | recordings | `VGM_Initialize`, `VGM_Play`, `VGM_Decode`; `LVGM_Initialize`, `LVGM_Play`, `LVGM_Decode` |
| `pcm/pcmenc`, `pcm/pcmplay` | samples | `PCM_Play_8K`, `PCM_Play` |

## Compression

| Module | Main functions |
|---|---|
| `compress` | `RLEp_UnpackToRAM`, `RLEp_UnpackToVRAM` |
| `compress/rle0` | `RLE0_UnpackToRAM`, `RLE0_UnpackToVRAM` |
| `compress/rle4` | `RLE4_UnpackToRAM`, `RLE4_UnpackToVRAM` |
| `compress/rle8` | `RLE8_UnpackToRAM`, `RLE8_UnpackToVRAM` |
| `compress/rleb` | `RLEb_UnpackToRAM`, `RLEb_UnpackToVRAM` |
| `compress/pletter` | `Pletter_UnpackToRAM`, `Pletter_UnpackToVRAM` |
| `compress/bitbuster` | `Bitbuster_UnpackToRAM`, `Bitbuster_UnpackToVRAM` |
| `compress/bitbuster2` | `Bitbuster2_UnpackToRAM`, `Bitbuster2_UnpackToVRAM` |
| `compress/lz48` | `LZ48_UnpackToRAM`, `LZ48_UnpackToVRAM` |
| `compress/zx0` | `ZX0_UnpackToRAM`, `ZX0_UnpackToVRAM` |
| `compress/unpack_vram`, `*_vram` | the functions to VRAM, added by the build; only the programs that call them have them |

## Disk and network

| Module | Contents | Main functions |
|---|---|---|
| `dos` | MSX-DOS 1 and 2 | `DOS_OpenFCB`, `DOS_OpenHandle`, `DOS_ReadHandle`, `DOS_FindFirstEntry` |
| `dos_mapper` | RAM mapper of MSX-DOS 2 | `DOSMapper_Init`, `DOSMapper_Alloc`, `DOSMapper_SetPage` |
| `tool/disk_save` | save files | `DiskSave_Initialize`, `DiskSave_Save`, `DiskSave_Load` |
| `tool/file` | copies a file, with MSX-DOS 2 (no header: declare the function) | `File_Copy` |
| `network/obsonet` | ObsoNET card | `ONET_Initialize` |

## Tools

| Module | Contents | Main functions |
|---|---|---|
| `tool/qrcode`, `tool/qrcode_tiny` | QR codes (choose one) | `QRCode_EncodeText`, `QRCode_GetModule` |
| `tool/kanji`, `tool/jis` | kanji and Japanese encodings | `Kanji_DetectLevel`, `SJIS_ToJIS` |
| `tool/sign` | finds another cartridge by its signature | `AppSign_Check` |
| `tool/mem_op` | shifts, increments on a memory block | `Mem_LShift`, `Mem_Inc` |
| `tool/reg` | calls with chosen registers | `Registers_CallBDOS` |
| `tool/tcl` | commands to openMSX | `TCL_Send` |
