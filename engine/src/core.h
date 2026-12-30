// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄             ▄▄  ▄  
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ██ ▀ ▄█▀▄ ██▀▄ ██ ▀ ▄  ▄▀██ 
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▀█▄▀ ▀█▄▀ ██ █ ██▀  ██  ▀██ 
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                          ▀▀  
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
#pragma once

// Library version
#define VERSION_MAJOR				1		// 4-bits (0-15)
#define VERSION_MINOR				6		// 6-bits (0-63)
#define VERSION_PATCH				3		// 6-bits (0-63)

// Macro: VERSION
// Combines major, minor, and patch versions into a single version number.
//
// Parameters:
//   a - Major version
//   b - Minor version
//   c - Patch version
#define VERSION(a, b, c)			((((a) & 0x0F) << 12) | (((b) & 0x3F) << 6) | ((c) & 0x3F))

// MSXgl version
#define MSXGL_VERSION				VERSION(VERSION_MAJOR, VERSION_MINOR, VERSION_PATCH)

//-----------------------------------------------------------------------------
// Basic types
//-----------------------------------------------------------------------------

// Boolean
typedef unsigned char				bool;	// 8 bits boolean type
#define TRUE						(1)		// Value for "TRUE" boolean
#define FALSE						(0)		// Value for "FALSE" boolean

#define TOGGLE(a)					(a) = !(a)     // Toggle boolean value
#define IS_TRUE(a)					((a) != FALSE) // Check if boolean is TRUE
#define IS_FALSE(a)					((a) == FALSE) // Check if boolean is FALSE

// Integer
typedef signed char					i8;		// 8 bits signed integer type
typedef unsigned char				u8;		// 8 bits unsigned integer type
typedef signed short				i16;	// 16 bits signed integer type
typedef unsigned short				u16;	// 16 bits unsigned integer type
typedef signed long					i32;	// 32 bits signed integer type
typedef unsigned long				u32;	// 32 bits unsigned integer type
typedef signed long long			i64;	// 64 bits signed integer type
typedef unsigned long long			u64;	// 64 bits unsigned integer type

// Float
typedef float						f32;	// 32 bits float type (IEEE 754)

// Character
typedef unsigned char				c8;		// 8 bits character type
typedef unsigned short				c16;	// 16 bits character type (UTF-16, JIS, etc.)

// Pointer
typedef void*						ptr;	// Pointer type
#ifndef NULL
#define NULL						(void*)0x0000	// Pointer "NULL" value
#endif

// Functions
typedef void (*callback)(void);				// Callback default signature

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------

// Deprecated labels
#include "deprecated.h"

// Library configuration
#include "config.h"

//-----------------------------------------------------------------------------
// Helper macros
//-----------------------------------------------------------------------------

// Get the number of elements of a static initialized structure
#define numberof(tab)				(sizeof(tab) / sizeof(tab[0]))

#define loop(a, b)					for (u8 a = 0; a < (b); ++a)
#define loopx(a)					for (u8 i##__LINE__ = 0; i##__LINE__ < a; ++i##__LINE__)

//-----------------------------------------------------------------------------
// Function attributes
//-----------------------------------------------------------------------------

// Calling convention (alefc, Z80): every parameter on the stack, one 16-bit
// word each, the first just above the return address; the result in HL (an
// 8-bit result in L); the caller removes the parameters.

// No prologue or epilogue: the function is its inline assembler, which finds
// its parameters and returns by itself. Placed before the declaration.
#define __NAKED						__attribute__((naked))

// Parameters packed into one value, in the registers a function finds them
// in once it has the value in HL (or DE:HL)
// For 8 bits parameter
#define FC8(a)						(u8)(a)					// L
// For 16 bits parameters
#define FC16(a)						(u16)(a)				// HL
#define FC88(a, b)					(u16)(((a) << 8) + (b))	// H, L
// For 32 bits parameters
#define FC32(a)						(u32)(a)															// DE:HL
#define FC1616(a, b)				(u32)(((u32)(a) << 16) + (b))										// DE, HL
#define FC1688(a, b, c)				(u32)(((u32)(a) << 16) + ((u16)(b) << 8) + (c))						// DE, H, L
#define FC8816(a, b, c)				(u32)(((u32)(a) << 24) + ((u32)(b) << 16) + (c))					// D, E, HL
#define FC8888(a, b, c, d)			(u32)(((u32)(a) << 24) + ((u32)(b) << 16) + ((u16)(c) << 8) + (d))	// D, E, H, L

//-----------------------------------------------------------------------------
// Bits handling
//-----------------------------------------------------------------------------

#define BIT_0						0x01	// LSB
#define BIT_1						0x02
#define BIT_2						0x04
#define BIT_3						0x08
#define BIT_4						0x10
#define BIT_5						0x20
#define BIT_6						0x40
#define BIT_7						0x80	// 8 bits MSB
#define BIT_8						0x0100
#define BIT_9						0x0200
#define BIT_10						0x0400
#define BIT_11						0x0800
#define BIT_12						0x1000
#define BIT_13						0x2000
#define BIT_14						0x4000
#define BIT_15						0x8000	// 16 bits MSB

#define BIT_SET(val, bit)			val |=  (1 << (bit))  		// Macro to set a given bit in an integer
#define BIT_CLR(val, bit)			val &= ~(1 << (bit))  		// Macro to clear a given bit in an integer
#define BIT_ISSET(val, bit)			(((val) & (1 << (bit))) != 0)	// Macro to tell if a given bit is set or not

#define SET_LOW(word, val)			((u8*)(&(word)))[0] = (val)
#define SET_HIGH(word, val)			((u8*)(&(word)))[1] = (val)
#define GET_LOW(word)				((u8*)(&(word)))[0]
#define GET_HIGH(word)				((u8*)(&(word)))[1]

//-----------------------------------------------------------------------------
// Misc.
//-----------------------------------------------------------------------------

// Macro to create a name by concatenating two part
#define MACRO_MERGE(a, b)			a##b

// Macro to include assembler code (alef-as syntax) into a C source file:
// `label` is the address of its first byte
#define INCLUDE_ASM(label, path)	__asm__(".globl " #label "\n" #label ":\n\t.include " #path "\n"); \
									extern const u8 label[]

// Macro to include binary data into a C source file: `label` is the address
// of its first byte
#define INCLUDE_BIN(label, path)	__asm__(".section .rodata\n.globl " #label "\n" #label ":\n\t.incbin " #path "\n.text\n"); \
									extern const u8 label[]

#define __FUNCTION__ 				__func__

//-----------------------------------------------------------------------------
// The C library functions a freestanding program provides itself (memory.c):
// what __builtin_memcpy and the like call
void* memcpy(void* dest, const void* src, unsigned int size);
void* memset(void* dest, int val, unsigned int size);
void* memmove(void* dest, const void* src, unsigned int size);
int memcmp(const void* a, const void* b, unsigned int size);
