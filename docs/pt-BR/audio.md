# Áudio

*[English](../en/audio.md)* · [Índice](README.md)

## Chips

| Chip | Módulo | Canais | Onde |
|---|---|---|---|
| PSG (AY-3-8910) | `psg` | 3 de tom, 1 de ruído | todo MSX |
| Konami SCC | `scc` | 5 de forma de onda | cartucho |
| MSX-Music (YM2413) | `msx-music` | 9 FM | FM-PAC, alguns MSX2+ |
| MSX-Audio (Y8950) | `msx-audio` | 9 FM, ADPCM | cartucho |

Só o PSG está em todos. Detecte os outros: `SCC_Initialize()`,
`MSXMusic_Detect()`, `MSXAudio_Detect()`.

## Escolher o player

| Módulo | Origem | Chips | Efeitos |
|---|---|---|---|
| `arkos/akg_player` | Arkos Tracker II | PSG | incluídos |
| `arkos/akm_player` | Arkos Tracker II | PSG, dados menores | incluídos |
| `arkos/aky_player`, `aky_6ch_player`, `aky_darky_player` | Arkos Tracker II | PSG, dois PSGs, Darky | não |
| `pt3/pt3_player` | Vortex Tracker II | PSG | com `ayfx` |
| `trilo/trilo_scc_player` | Trilo Tracker | SCC e PSG | incluídos |
| `wyz/wyz_player`, `wyz/wyz_player2` | WYZ Tracker | PSG | incluídos |
| `ndp/ndp_player` | NDP | PSG | incluídos |
| `vgm/vgm_player` | gravações VGM | PSG, SCC, FM | não |
| `vgm/lvgm_player` | lVGM, um VGM mais leve | PSG, SCC, FM | não |
| `ayfx/ayfx_player` | ayFX Editor | PSG | só efeitos |
| `pcm/pcmenc`, `pcm/pcmplay` | som amostrado | PSG | ocupa a CPU |

Para um primeiro jogo: PT3 com ayFX, ou Arkos AKG. O VGM grava cada escrita nos
registradores, e os dados são grandes. Um som PCM para o jogo enquanto toca:
deixe-o para títulos e transições.

## Música e efeitos juntos

Tudo roda uma vez por quadro. Prepare os registradores num buffer e envie-os
primeiro na próxima interrupção: o andamento fica estável, seja qual for o tempo
da decodificação.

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
	PT3_UpdatePSG();		// envia os registradores preparados no quadro anterior
	PT3_Decode();			// próximo quadro da música, no buffer
	ayFX_Update();			// o efeito, sobre a música, no mesmo buffer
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

ayFX_PlayBank(id, priority);        // 0 é a maior prioridade, 15 a menor
```

Instale a função com `BIOS_SetHookCallback(H_TIMI, VBlankHook)`, ou com
`Game_SetVSyncCallback(VBlankHook)` quando usar `game/state`.

* **Dados PT3**: a biblioteca usa `PT3_SKIP_HEADER`; remova os 100 primeiros
  bytes do arquivo, ou passe o endereço dele mais 100. Use a tabela de notas com
  que a música foi feita (`pt3_notetable0.h` a `3.h`).
* **Buffer do ayFX**: a biblioteca escreve no buffer do player PT3
  (`AYFX_BUFFER_PT3`). Para usar o ayFX sem o PT3, monte o engine com
  `AYFX_BUFFER=AYFX_BUFFER_DEFAULT` e chame `PSG_Apply()`. Veja
  [opções do engine](build-system.md#opções-do-engine).
* Deixe a voz menos importante no canal dos efeitos.

## Arkos Tracker

```c
AKG_SetEventCallback(OnEvent);      // obrigatório antes da primeira atualização
AKG_Play(0, (const void*)MUSIC_ADDR);
u8 count = AKG_InitSFX((const void*)SFX_ADDR);
// a cada quadro
AKG_Update();
AKG_PlaySFX(1, 2, 0);               // efeito 1, canal 2, volume máximo
```

Os dados contêm endereços absolutos: exporte a música para o endereço em que ela
vai ficar, e coloque-a exatamente ali. Um segmento de ROM com mapper é o lugar
mais simples ([mappers](architecture.md#mappers-de-rom)). O player guarda as
variáveis num endereço fixo, `ARKOS_BUFFER_ADDR`: 0xC100 no MSX1 e 0xF000 nos
outros. Confira no arquivo `.map` que as suas variáveis não chegam lá.

No tracker os efeitos começam em 1; veja `ARKOS_SFX_START_IDX`.

## Trilo Tracker (SCC)

```c
TriloSCC_Initialize();
TriloSCC_SetFrequency(Sys_Is50Hz() ? TRILO_50HZ : TRILO_60HZ);
TriloSCC_SetToneTable(g_PSG_A445_Konami);
TriloSCC_LoadMusic(g_Song);
// a cada quadro
TriloSCC_Apply();                   // envia
TriloSCC_Update();                  // prepara o próximo
```

Com `TARGET = ROM_KONAMI_SCC` o chip está no seu próprio cartucho. O exemplo
completo é o `s_trilo`.

## VGM e lVGM

`VGM_Pause` e `LVGM_Pause` silenciam os chips, e `VGM_Resume` e `LVGM_Resume`
continuam de onde a música parou. Depois de `VGM_Stop` ou `LVGM_Stop`, retomar
recomeça a música do início.

A callback de notificação do lVGM devolve `TRUE` para seguir, ou `FALSE` quando mudou
o ponteiro de reprodução com `LVGM_SetPointer`. Veja `s_lvgm`.

## PSG direto

Para efeitos simples, sem player:

```c
void SFX_Jump()
{
	PSG_SetTone(PSG_CHANNEL_A, 200);        // período: quanto maior, mais grave
	PSG_SetVolume(PSG_CHANNEL_A, 12);       // 0 a 15
	PSG_EnableTone(PSG_CHANNEL_A, TRUE);
}
```

Com `PSG_USE_NOTES=TRUE`, `PSG_SetNote(PSG_CHANNEL_A, NOTE_A, 3)` define o período
por nota e oitava (0 a 7); esta é o Lá de 440 Hz. Exemplo: `s_psg`.
Essa opção muda o engine: veja [opções do engine](build-system.md#opções-do-engine).

A biblioteca trabalha no modo indireto (`PSG_INDIRECT`): essas funções mudam um
buffer, e **nada soa até `PSG_Apply()`**, uma vez por quadro. O período é 111861
dividido pela frequência em Hz: 254 para o Lá 4 (440 Hz).

## Música numa ROM com mapper

Se o player lê os dados de um banco, a interrupção precisa selecionar o segmento
da música e restaurar o anterior:

```c
void VBlankHook()
{
	u8 prev = GET_BANK_SEGMENT(3);
	SET_BANK_SEGMENT(3, MUSIC_SEGMENT);
	AKG_Update();
	SET_BANK_SEGMENT(3, prev);
}
```

## 50 e 60 Hz

O player avança um passo por chamada: uma música feita para 50 Hz fica 20% mais
rápida em 60 Hz. Com `Game_SetVSyncCallback()` e as opções padrão, a chamada
acontece 50 vezes por segundo em toda máquina. Com o seu próprio hook, pule uma
chamada em cada seis quando `Sys_Is60Hz()`. Os players VGM e Trilo levam a
frequência em conta.

## Silêncio

Pare o som ao sair ou pausar: `PSG_Mute()`, `PT3_Pause()`, `AKG_Stop()`,
`ayFX_Mute()`, `TriloSCC_Pause()`.
