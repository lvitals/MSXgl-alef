; Trilo Tracker SCC replayer: the assembly part of trilo_scc_player.c
#include "config.h"

; Replayer options
#ifdef TRILO_USE_SFXPLAY
	#define SFXPLAY_ENABLED		1	// Enable the SFX functionality.
#else
	#define SFXPLAY_ENABLED		0
#endif
#ifdef TRILO_USE_TREMOLO
	#define TREMOLO_OFF			0	// Removes tremolo code making the replayer a little bit faster.
#else
	#define TREMOLO_OFF			1
#endif
#ifdef TRILO_USE_TAIL
	#define TAIL_ON				1	// Limit minimal volume to 1.
#else
	#define TAIL_ON				0
#endif

	.bss
	.globl	replay_ram_start
replay_ram_start:
#include "scc_player/ttreplaySCCRAM.asm"
#include "scc_player/ttsfxplay_RAM.asm"
	.globl	replay_ram_end
replay_ram_end:

	.text
	.globl	TRACK_ToneTable_PSG	; used by trilo_scc_player.c
#include "scc_player/ttreplaySCC.asm"
#include "scc_player/ttreplaySCCDAT.asm"
#include "scc_player/ttsfxplay.asm"
