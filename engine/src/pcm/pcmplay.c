// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄   ▄▄   ▄ ▄ 
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ██ ▀ ██▀█ 
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██   ▀█▄▀ ██ █ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// PCM Player
//
// MIT License
//
// Copyright (c) 2022 Hitoshi Iwai (aburi6800)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//─────────────────────────────────────────────────────────────────────────────
#include "pcmplay.h"
#include "asm.h"

//=============================================================================
// OPTIONS VALIDATION
//=============================================================================

// PCMPLAY_FREQ
#ifndef PCMPLAY_FREQ
	#warning PCMPLAY_FREQ is not defined in "msxgl_config.h"! Default value will be used: PCMPLAY_8K
	#define PCMPLAY_FREQ			PCMPLAY_8K
#endif

// PCMPLAY_USE_RESTORE
#ifndef PCMPLAY_USE_RESTORE
	#warning PCMPLAY_USE_RESTORE is not defined in "msxgl_config.h"! Default value will be used: TRUE
	#define PCMPLAY_USE_RESTORE		FALSE
#endif

//=============================================================================
// ワークエリア
// プログラム起動時にcrtでゼロでramに設定される 
//=============================================================================

//-----------------------------------------------------------------------------
// PSGレジスタバックアップ
//-----------------------------------------------------------------------------
#if (PCMPLAY_USE_RESTORE)
u8 PCMPLAY_PSGREG_BACKUP[16];
#endif

//-----------------------------------------------------------------------------
// Play a PCM sound at 8 or 11 KHz (synchronously).
// PCMPLAY_FREQ define must be PCMPLAY_8K or PCMPLAY_11K.
__NAKED void PCM_Play(void* addr, u16 size)
{
	// addr: (SP+2), size: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)	// addr
		ld e,(iy+4)
		ld d,(iy+5)	// size
		// =============================================================================
		// PSG PCM Driver
		// =============================================================================
		GICINI = 0x0090	// PSGの初期化アドレス
		WRTPSG = 0x0093	// PSGレジスタへのデータ書込アドレス
		RDPSG = 0x0096	// PSGレジスタへのデータ読み出し
		// =============================================================================
		// PCMPLAY
		// IN :
		// - HL PCMDATA START ADDR
		// - DE PCMDATA SIZE
		// NOTICE :
		// - 再生中は割り込みが禁止されます
		// =============================================================================
	PCMPLAY:
		di
		// PSG REGISTER BACKUP
		exx
#if (PCMPLAY_USE_RESTORE)
		ld b,16
		ld hl,+PCMPLAY_PSGREG_BACKUP
	PCMPLAY_INIT:
		ld a,b
		dec a
		call RDPSG
		ld (hl),a
		inc hl
		djnz PCMPLAY_INIT
#endif
		// PSG REGISTER INITIALIZE
		call GICINI
		// PSG CH A〜CH C TONE RESET
		xor a
		ld e,a
		ld b,6
	PCMPLAY_TONERESET:
		call WRTPSG
		inc a
		djnz PCMPLAY_TONERESET
		ld c,0xA1
		ld d,0
		exx
	PCMPLAY_LOOP:
		// GET TONE DATA
		ld a,(hl)
		inc hl
		exx
		ld e,a
		ld hl,+PCMPLAY_SAMPLE_TABLE
		add hl,de
		ld b,(hl)
		inc h
		ld e,(hl)
		inc h
		ld h,(hl)
		// CHANGE CH A〜CH C LEVEL
		ld a,8
		out (0xA0),a	// play as fast as possible
		out (c),b
		inc a
		out (0xA0),a
		out (c),e
		inc a
		out (0xA0),a
		out (c),h
#if (PCMPLAY_FREQ == PCMPLAY_8K)
		ld b,16	// 8K timing wait loop
#else // (PCMPLAY_FREQ & PCMPLAY_11K)
		ld b,8	// 11K timing wait loop
#endif
	PCMPLAY_WAITLOOP:
		djnz PCMPLAY_WAITLOOP
		exx
		dec de
		ld a,d
		or e
		jp nz,PCMPLAY_LOOP
		ei
#if (PCMPLAY_USE_RESTORE)
		// PSG REGISTER RESTORE
		ld b,16
		xor a
		ld hl,+PCMPLAY_PSGREG_BACKUP
	PCMPLAY_END:
		ld e,(hl)
		call WRTPSG
		inc a
		inc hl
		djnz PCMPLAY_END
#endif
		ret
		// =============================================================================
		// 定数エリア
		// romに格納される
		// =============================================================================
	PCMPLAY_SAMPLE_TABLE:
		.db 0,1,2,3,4,3,5,3,4,5,6,6,5,6,6,6
		.db 6,6,7,6,7,8,8,8,7,7,9,7,9,9,8,8
		.db 9,9,8,9,9,9,9,9,10,10,10,10,9,9,10,10
		.db 10,10,9,10,11,11,11,11,11,11,11,11,10,10,10,11
		.db 11,11,11,11,11,11,11,12,11,11,12,12,11,12,11,12
		.db 12,12,12,11,12,11,12,12,12,12,11,12,12,12,12,11
		.db 12,13,12,13,11,13,13,13,13,13,13,11,13,13,13,13
		.db 13,13,13,12,13,13,13,12,12,13,12,13,13,13,13,13
		.db 13,12,13,13,13,13,13,13,13,14,13,13,14,14,14,14
		.db 14,14,13,14,14,13,14,14,14,14,14,14,13,14,14,14
		.db 14,14,14,13,14,14,13,14,14,13,13,14,14,14,14,14
		.db 14,14,14,14,13,14,14,13,14,14,14,14,14,14,13,14
		.db 14,14,15,14,15,15,15,15,15,15,15,15,15,15,15,15
		.db 14,15,15,15,15,15,15,14,15,15,15,15,15,15,15,15
		.db 15,15,15,15,15,15,15,15,15,15,15,14,15,14,14,14
		.db 14,14,15,15,14,15,15,14,15,15,15,15,15,15,15,14
		.db 0,0,0,0,0,2,0,2,2,3,1,2,4,4,3,4
		.db 4,5,4,5,5,2,3,4,6,6,1,6,2,3,6,7
		.db 5,6,7,6,6,6,7,6,4,4,5,6,8,7,6,6
		.db 7,6,8,7,3,4,3,4,4,5,5,5,8,9,9,7
		.db 7,7,8,7,8,8,8,2,8,9,3,5,9,5,8,6
		.db 6,7,6,10,7,9,8,7,8,8,9,8,8,9,8,10
		.db 9,0,8,1,10,2,3,4,4,5,6,10,6,6,6,7
		.db 6,7,7,10,8,8,7,11,11,8,11,8,9,9,9,8
		.db 9,11,9,9,10,10,10,10,10,0,10,9,2,2,4,3
		.db 4,4,11,5,5,11,7,7,7,7,7,8,10,8,8,8
		.db 8,8,9,11,9,9,12,8,9,12,11,9,10,10,9,10
		.db 10,10,10,9,11,10,10,12,10,10,11,11,11,10,12,11
		.db 11,11,0,11,1,2,3,4,3,4,4,5,5,5,6,7
		.db 12,7,7,7,8,7,8,12,8,8,8,9,8,9,9,9
		.db 8,9,9,9,9,10,10,9,10,10,10,13,9,13,13,13
		.db 13,13,10,11,13,11,10,13,11,11,11,11,11,10,10,12
		.db 0,0,0,0,0,0,0,1,1,0,0,0,1,0,2,2
		.db 3,2,1,4,1,1,1,1,3,4,0,5,1,1,4,1
		.db 1,0,4,2,3,4,1,5,1,2,1,0,2,6,3,4
		.db 1,5,6,4,0,0,2,2,3,2,3,4,6,2,3,2
		.db 3,4,0,5,2,3,4,0,5,0,2,0,3,2,7,1
		.db 2,0,4,0,3,7,0,5,2,3,8,4,5,0,6,7
		.db 3,0,7,0,8,1,1,1,2,1,0,9,2,3,4,1
		.db 5,3,4,7,1,2,6,1,2,5,4,6,2,3,4,7
		.db 5,7,6,6,0,1,2,3,4,0,5,8,0,1,0,2
		.db 2,3,0,3,4,3,0,1,2,3,4,0,9,2,3,4
		.db 4,5,0,8,2,3,0,7,5,3,9,6,0,1,7,3
		.db 4,4,5,8,10,6,6,8,7,7,0,0,1,8,9,4
		.db 5,5,0,6,0,0,0,0,2,2,3,2,3,4,3,0
		.db 1,2,3,4,0,5,2,6,4,4,5,0,6,2,3,4
		.db 7,5,5,6,6,0,1,7,3,4,4,0,8,2,3,4
		.db 4,5,7,0,6,1,8,7,4,5,5,6,6,9,9,11
		ret
	__endasm;
}
