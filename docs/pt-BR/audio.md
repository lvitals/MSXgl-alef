# Áudio

*[English](../en/audio.md)* · [Índice](README.md)

## Chips

| Chip | Módulo | Canais | Onde |
|---|---|---|---|
| PSG (AY-3-8910) | `psg` | 3 de tom, 1 de ruído | todo MSX |
| Konami SCC | `scc` | 5 de forma de onda | cartucho |
| MSX-Music (YM2413) | `msx-music` | 9 FM | FM-PAC, alguns MSX2+ |
| MSX-Audio (Y8950) | `msx-audio` | 9 FM, ADPCM | cartucho |
| OPL4 (YMF278) | `audio/opl4` | 18 FM, 24 de onda | cartucho Moonsound |
| OPNA (YM2608) | `audio/opna` | 3 de tom, 6 FM, 6 de ritmo, ADPCM | cartucho Makoto |

Só o PSG está em todos. Detecte os outros: `SCC_Initialize()`,
`MSXMusic_Detect()`, `MSXAudio_Detect()`, `OPL4_Initialize(modo)`,
`OPNA_Initialize()`.

## Escolher o player

| Módulo | Origem | Chips | Efeitos |
|---|---|---|---|
| `arkos/akg_player` | Arkos Tracker II | PSG | incluídos |
| `arkos/akm_player` | Arkos Tracker II | PSG, dados menores | incluídos |
| `arkos/aky_player`, `aky_6ch_player`, `aky_darky_player` | Arkos Tracker II | PSG, dois PSGs, Darky | com `AKY_USE_SFX` |
| `arkos/aky_9ch_player`, `aky_12ch_player` | Arkos Tracker II | PSG e Darky; o mesmo com um PSG externo | com `AKY_USE_SFX` |
| `pt3/pt3_player` | Vortex Tracker II | PSG | com `ayfx` |
| `trilo/trilo_scc_player` | Trilo Tracker | SCC e PSG | incluídos |
| `wyz/wyz_player`, `wyz/wyz_player2` | WYZ Tracker | PSG | incluídos |
| `ndp/ndp_player` | NDP | PSG | incluídos |
| `vgm/vgm_player` | gravações VGM | PSG (dois), SCC, FM, OPL4, OPNA | não |
| `vgm/lvgm_player` | lVGM, um VGM mais leve | PSG (dois), SCC, FM, OPL4, OPNA | não |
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

Os players AKY têm efeitos quando o engine é montado com `AKY_USE_SFX=TRUE`:
`AKY_InitSFX`, `AKY_PlaySFX` e `AKY_StopSFX`, e o mesmo com os prefixos
`AKY6ch_`, `AKYDarky_`, `AKY9ch_` e `AKY12ch_`. Com vários PSGs, os efeitos tocam
no último: deixe nele as vozes menos importantes. As variáveis ocupam até 182
bytes, com 12 canais e efeitos. Exemplo: `s_aky`.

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

`VGM_Initialize` e `LVGM_Initialize` preparam todos os chips que o player pode
usar, e `VGM_Mute` e `LVGM_Mute` os silenciam. Para saber do que uma música
precisa antes de tocá-la: `VGM_GetFileChips(dados)` e `LVGM_GetFileDevices(dados)`.

| Dados | VGM | lVGM |
|---|---|---|
| segundo PSG | quando `PSG_CHIP` tem dois chips | `LVGM_USE_PSG2` |
| OPL2, OPL3, OPL4 (Moonsound) | `VGM_USE_OPL4` | `LVGM_USE_OPL4` |
| OPN, OPNA (Makoto) | `VGM_USE_OPNA` | `LVGM_USE_OPNA` |
| ADPCM do MSX-Audio | `MSXAUDIO_USE_ADPCM` | `MSXAUDIO_USE_ADPCM` |

Os comandos dos outros chips são pulados. O formato do lVGM está em
`engine/src/vgm/lvgm.txt`; `LVGM_USE_REPLAY=FALSE` deixa o player menor quando os
dados não têm o comando "replay" (`FB`). Exemplos: `s_vgm`, `s_vgmfm`, `s_lvgm`.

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

`PSG_GetTone`, `PSG_GetNoise`, `PSG_GetMixer`, `PSG_GetVolume`, `PSG_GetEnvelope`
e `PSG_GetShape` leem os valores atuais: do buffer no modo indireto, do chip no modo
direto. Neste, chame-as com as interrupções desligadas: a BIOS também seleciona
registradores do PSG.

## Vários PSGs

`PSG_CHIP` é a soma dos chips a usar, até cinco PSGs:

| Valor | Chip | PSGs |
|---|---|---|
| `PSG_INTERNAL` | o da máquina | 1 |
| `PSG_EXTERNAL` | cartucho na porta 10h | 1 |
| `PSG_DARKY` | cartucho Darky | 2 |
| `PSG_OPNA` | parte PSG do cartucho Makoto | 1 |

`PSG_BOTH` é `PSG_INTERNAL+PSG_EXTERNAL`. Os PSGs são numerados a partir de 0, na
ordem da tabela. As funções de registrador e de canal recebem o número do PSG no
próprio parâmetro:

```c
PSG_Initialize();                                               // necessária com o Darky e o OPNA
PSG_SetVolume(PSG_DEVICE_CHAN(1, PSG_CHANNEL_A), 12);           // segundo PSG
PSG_SetRegister(PSG_DEVICE_REG(2, PSG_REG_NOISE), 10);          // terceiro PSG
PSG_Apply();                                                    // envia os buffers de todos
```

Com `PSG_USE_DETECTION=TRUE`, `PSG_DetectDevice(1)` diz se um PSG responde, e
`PSG_GetPresentChips()` devolve os chips presentes. Os buffers são `g_PSG_Regs`,
`g_PSG2_Regs`... `g_PSG5_Regs`; ayFX, NDP e WYZ2 podem tocar no segundo.

## Amostras: ADPCM e memória de onda

```c
MSXAudio_ADPCMLoad(dados, endereco, tamanho);   // MSXAUDIO_USE_ADPCM=TRUE
OPNA_ADPCMLoad(dados, endereco, tamanho);
OPNA_ADPCMSetFrequency(16);                     // kHz
OPNA_ADPCMPlay(endereco, tamanho, FALSE);
OPL4_WaveLoad(dados, 0x20, 0x0000, bytes);      // a RAM começa em 200000h
```

Na ADPCM, o endereço e o tamanho são em unidades de 4 bytes. As cargas esperam o
chip: faça-as antes de a música começar. `MSXAudio_ADPCMLoad` pode ser chamada com
as interrupções ligadas ou não.

## Medidores de volume

Cada chip pode dizer o que os seus canais tocam: `..._GetChannelCount()`,
`..._GetChannelType(canal)` e `..._GetChannelVolume(canal)` (0 a 15), para `PSG`,
`SCC`, `MSXMusic`, `MSXAudio`, `OPL4` e `OPNA`. Monte o engine com
`PSG_USE_CHANNEL=TRUE`, `SCC_USE_CHANNEL=TRUE` etc. Os canais FM dão 15 quando a
tecla está ligada, ou esteve desde a última chamada, e 0 nos outros casos.

Essas funções seguem os valores passados a `..._SetRegister`. Um player que
escreve no chip por conta própria, como o Arkos e o Trilo, não é visto, a não ser
no PSG em modo direto, cujos registradores são lidos do chip.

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
