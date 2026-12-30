# Referência dos módulos

*[English](../en/module-reference.md)* · [Índice](README.md)

O nome da primeira coluna vai em `MODULES`. O cabeçalho tem o mesmo caminho:
`game/pawn` é `#include "game/pawn.h"`. O `msxgl.h` já inclui `core`, `system`,
`bios`, `vdp`, `draw`, `print`, `input`, `memory`, `math`, `color`, `clock`,
`compress` e `string`. Os cabeçalhos descrevem cada função.

## Núcleo

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `system` | slots, endereços, informação da máquina | `Sys_GetMSXVersion`, `Sys_Is50Hz`, `Sys_SetPageSlot`, `Halt`, `Peek`, `Poke` |
| `bios` | rotinas e hooks da BIOS | `BIOS_SetHookCallback`, `BIOS_ClearHook`, `BIOS_SetKeyClick`, `BIOS_Exit`, `BIOS_InterSlotRead` |
| `memory` | cópia, preenchimento, heap, alocação dinâmica | `Mem_Copy(src, dst, n)`, `Mem_Set(value, dst, n)`, `Mem_HeapAlloc`, `Mem_DynamicAlloc` |
| `math` | números aleatórios, divisão por 10, operações de bits | `Math_GetRandom8`, `Math_GetRandom16`, `Math_SetRandomSeed16`, `Math_Div10` |
| `string` | números para texto, formatação | `String_FromUInt16ZT`, `String_Format` |
| `clock` | data, hora, 6 bytes de dados gravados (MSX2) | `RTC_GetHour`, `RTC_SaveData`, `RTC_LoadData` |
| `crypt` | dados de e para um código legível | `Crypt_SetKey`, `Crypt_Encode`, `Crypt_Decode` |
| `fsm` | máquina de estados com início, atualização e fim | `FSM_SetState`, `FSM_Update` |
| `localize` | textos em vários idiomas | `Loc_Initialize`, `Loc_SetLanguage`, `Loc_GetText` |
| `debug` | rastros e medição | `DEBUG_LOG`, `DEBUG_BREAK` |

Cabeçalhos sem módulo: `core.h` (tipos `u8`, `i16`..., macros), `color.h`,
`ascii.h`, `fixed_point.h`, `rom_mapper.h` (`SET_BANK_SEGMENT`),
`memory_mapper.h` (mapper de RAM), `mutex.h`, `timer.h` (turbo R),
`system_port.h`, `bios_hook.h`, `bios_var.h`, `basic_usr.h`, `extbios.h`.

## Vídeo

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `vdp` | modos, VRAM, sprites, paleta, comandos | `VDP_SetMode`, `VDP_WriteVRAM`, `VDP_SetSpriteSM1`, `VDP_CommandHMMM` |
| `print` | texto em todos os modos | `Print_SetTextFont`, `Print_DrawText`, `Print_DrawFormat` |
| `draw` | linhas, caixas, círculos (modos bitmap) | `Draw_Line`, `Draw_Box`, `Draw_FillBox`, `Draw_Circle` |
| `tile` | tiles nos modos bitmap (MSX2) | `Tile_LoadBank`, `Tile_DrawMapChunk`, `Tile_DrawScreen` |
| `scroll` | janela sobre um mapa grande | `Scroll_Initialize`, `Scroll_SetOffsetH`, `Scroll_UpdateWithSAT` |
| `sprite_fx` | corta, espelha, mascara e gira formas | `SpriteFX_FlipHorizontal16`, `SpriteFX_RotateRight16` |
| `v9990` | Graphics 9000 | `V9_SetRegister`, `V9_FillVRAM_CurrentAddr` |
| `msxi/msxi_unpack` | bitmaps recortados ou em RLE, para a VRAM | `MSXi_UnpackToVRAM_*` |
| `mgv/mgv_player` | player de vídeo (MSX2) | `MGV_Play`, `MGV_Decode`, `MGV_VBlankHandler` |
| `mgc/mgc_player` | cinemáticas: texto, sprites, paleta, música, vídeos | `MGC_InitializeEx`, `MGC_Update`, `MGC_InterruptHandler` |

## Jogo

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `game/state` | laço principal, estados, sincronização | `Game_Start`, `Game_SetState`, `Game_WaitVSync`, `Game_Exit` |
| `game/pawn` | personagens: camadas, animação, física | `Pawn_Initialize`, `Pawn_Update`, `Pawn_CommitDraw` |
| `game/menu` | páginas de menu | `Menu_Initialize`, `Menu_Display`, `Menu_Update` |
| `game/sequence` | sequências de imagens com áreas clicáveis | `Sequence_Play`, `Sequence_Update` |
| `game/bitfield` | indicadores de um bit | `BitField_Enable`, `BitField_Get`, `BitField_GetData` |

## Entrada e dispositivos

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `input` | teclado, joystick e mouse juntos | `Keyboard_Read`, `Joystick_Read`, `Mouse_Read` |
| `keyboard`, `joystick`, `mouse` | cada um sozinho, no lugar do `input` | |
| `input_manager` | clique, segurar, clique duplo | `IPM_Initialize`, `IPM_Update`, `IPM_RegisterEvent` |
| `device/joymega` | controles de Mega Drive | `JoyMega_Read3`, `JoyMega_Read6` |
| `device/ninjatap` | até 8 jogadores | `NTap_Update`, `NTap_IsPressed` |
| `device/paddle` | paddle | `Paddle_Update`, `Paddle_GetAngle` |
| `device/lightgun` | pistolas de luz: ASCII, Gun-Stick, Phenix | `LightGun_Read`, `LightGun_Phenix_Update`, `LightGun_Phenix_Calibrate` |
| `device/jsx` | controles analógicos | `JSX_Detect`, `JSX_Read` |
| `device/msx-hid` | identificação de dispositivos | `HID_Detect` |
| `device/printer` | impressora | `Printer_SendString` |
| `device/pac` | memória do PAC | `PAC_Initialize`, `PAC_Write`, `PAC_Read`, `PAC_Check` |

`device/wavegame.h` é só um cabeçalho, para dispositivos WaveGame.

## Som

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `psg` | PSG | `PSG_SetTone`, `PSG_GetTone`, `PSG_SetVolume`, `PSG_Apply`, `PSG_Mute` |
| `scc` | Konami SCC | `SCC_Initialize`, `SCC_LoadWaveform`, `SCC_SetFrequency` |
| `msx-music`, `msx-audio` | FM | `..._Detect`, `..._SetRegister`, `..._Mute`, `MSXAudio_ADPCMLoad` |
| `audio/opl4` | Moonsound (OPL2/3/4) | `OPL4_Initialize`, `OPL4_SetWaveRegister`, `OPL4_WaveLoad`, `OPL4_Mute` |
| `audio/opna` | Makoto (OPN, OPNA) | `OPNA_Initialize`, `OPNA_SetRegister`, `OPNA_ADPCMPlay`, `OPNA_Mute` |
| `arkos/akg_player` | Arkos, geral | `AKG_Play`, `AKG_Update`, `AKG_PlaySFX` |
| `arkos/akm_player` | Arkos, pequeno | `AKM_Play`, `AKM_Update`, `AKM_PlaySFX` |
| `arkos/aky_player`, `arkos/aky_6ch_player`, `arkos/aky_9ch_player`, `arkos/aky_12ch_player`, `arkos/aky_darky_player` | Arkos, rápido | `AKY_Play`, `AKY_Update`, `AKY_PlaySFX` |
| `ayfx/ayfx_player` | efeitos sonoros | `ayFX_InitBank`, `ayFX_PlayBank`, `ayFX_Update` |
| `standalone/ayfx_player` | o mesmo, no lugar do anterior | |
| `pt3/pt3_player` | Vortex Tracker | `PT3_InitSong`, `PT3_Decode`, `PT3_UpdatePSG` |
| `trilo/trilo_scc_player` | Trilo Tracker | `TriloSCC_LoadMusic`, `TriloSCC_Update`, `TriloSFX_Play` |
| `wyz/wyz_player`, `wyz/wyz_player2` | WYZ Tracker (escolha um) | `WYZ_Initialize`, `WYZ_Decode` |
| `ndp/ndp_player` | NDP | `NDP_SetMusicData`, `NDP_Play`, `NDP_Update` |
| `vgm/vgm_player`, `vgm/lvgm_player` | gravações | `VGM_Initialize`, `VGM_Play`, `VGM_Decode`; `LVGM_Initialize`, `LVGM_Play`, `LVGM_Decode` |
| `pcm/pcmenc`, `pcm/pcmplay` | som amostrado | `PCM_Play_8K`, `PCM_Play` |

## Compressão

| Módulo | Funções principais |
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
| `compress/unpack_vram`, `*_vram` | as funções para VRAM, incluídas pela montagem; só os programas que as chamam ficam com elas |

## Disco e rede

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `dos` | MSX-DOS 1 e 2 | `DOS_OpenFCB`, `DOS_OpenHandle`, `DOS_ReadHandle`, `DOS_FindFirstEntry` |
| `dos_mapper` | mapper de RAM do MSX-DOS 2 | `DOSMapper_Init`, `DOSMapper_Alloc`, `DOSMapper_SetPage` |
| `tool/disk_save` | arquivos de gravação | `DiskSave_Initialize`, `DiskSave_Save`, `DiskSave_Load` |
| `tool/file` | copia um arquivo, com o MSX-DOS 2 (sem cabeçalho: declare a função) | `File_Copy` |
| `network/obsonet` | placa ObsoNET | `ONET_Initialize` |

## Ferramentas

| Módulo | Conteúdo | Funções principais |
|---|---|---|
| `tool/qrcode`, `tool/qrcode_tiny` | QR codes (escolha um) | `QRCode_EncodeText`, `QRCode_GetModule` |
| `tool/kanji`, `tool/jis` | kanji e codificações japonesas | `Kanji_DetectLevel`, `SJIS_ToJIS` |
| `tool/sign` | acha outro cartucho pela assinatura | `AppSign_Check` |
| `tool/mem_op` | deslocamentos e incrementos num bloco de memória | `Mem_LShift`, `Mem_Inc` |
| `tool/reg` | chamadas com registradores escolhidos | `Registers_CallBDOS` |
| `tool/tcl` | comandos para o openMSX | `TCL_Send` |
