// ____________________________ 
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │  ▄▄▄   ▄▄▄  ▄▄▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██▄▀ ▀█▄  ██  
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ██   ▄▄█▀ ▀█▄█
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// DARKY handler module
//
// References:
//  - AY-3-8910 Programmable Sound Generator Data Manual
//     http://map.grauw.nl/resources/sound/generalinstrument_ay-3-8910.pdf

//─────────────────────────────────────────────────────────────────────────────
#pragma once

#include "core.h"

//=============================================================================
// DEFINES
//=============================================================================

// 40H W: Using 170 as ID to enable Darky switched I/O 41H..4FH
#define P_DARKY_ENABLE				0x40
#define DARKY_ID					170

// 41H RW: CPLD control register
#define P_DARKY_CPLD				0x41

// 42H RW: Internal register (b7=’1’-address and b7=’0’-Data)
#define P_DARKY_REG					0x42

// 44H W: PSG 1 Index
#define P_DARKY_PSG1_IDX			0x44

// 45H W: PSG 1 Data write
#define P_DARKY_PSG1_DATA			0x45

// 46H R: PSG 1 Data read
#define P_DARKY_PSG1_READ			0x46

// 4CH W: PSG 2 Index
#define P_DARKY_PSG2_IDX			0x4C

// 4DH W: PSG 2 Data write
#define P_DARKY_PSG2_DATA			0x4D

// 4EH R: PSG 2 Data read
#define P_DARKY_PSG2_READ			0x4E
