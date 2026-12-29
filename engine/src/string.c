// ____________________________
// ██▀▀█▀▀██▀▀▀▀▀▀▀█▀▀█        │   ▄▄▄ ▄▄       ▄
// ██  ▀  █▄  ▀██▄ ▀ ▄█ ▄▀▀ █  │  ▀█▄  ██▀ ██▄▀ ▄  ██▀▄ ▄▀██
// █  █ █  ▀▀  ▄█  █  █ ▀▄█ █▄ │  ▄▄█▀ ▀█▄ ██   ██ ██ █  ▀██
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀────────┘                         ▀▀
//  by Guillaume 'Aoineko' Blanchard under CC BY-SA license
//─────────────────────────────────────────────────────────────────────────────
// String handling module
//─────────────────────────────────────────────────────────────────────────────
#include "core.h"
#include "string.h"

#if (STRING_USE_FORMAT)
// Table use to quick decimal-to-hexadecimal conversion
static const c8 g_HexChar[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
#endif

//
enum STRINT_PAD
{
	STRINT_PAD_NONE = 0,
	STRINT_PAD_ZERO,
	STRINT_PAD_SPACE,
};

#if (STRING_USE_FROM_UINT8)
//-----------------------------------------------------------------------------
// Write the decimal digits of A at DE (DE goes past them; BC, AF' changed)
__asm
	.text
string_from_uint8_a:
	ld c,-100
	call 1f
	ld c,-10
	call 1f
	ld c,-1
1:
	ld b,'0'-1
2:
	inc b
	add a,c
	jr c,2b
	sub c	// works as add 100/10/1
	ex af,af
	ld a,b
	ld (de),a
	inc de
	ex af,af
	ret
__endasm;

//-----------------------------------------------------------------------------
// Create a zero-terminated string from a 8-bits unsigned integer
__NAKED void String_FromUInt8ZT(u8 value, c8* string)
{
	// value: (SP+2), string: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)
		ld e,(iy+4)
		ld d,(iy+5)
		call string_from_uint8_a
		xor a
		ld (de),a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Create a string from a 8-bits unsigned integer
__NAKED void String_FromUInt8(u8 value, c8* string)
{
	// value: (SP+2), string: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld a,(iy+2)
		ld e,(iy+4)
		ld d,(iy+5)
		jp string_from_uint8_a
	__endasm;
}
#endif // (STRING_USE_FROM_UINT8)


#if (STRING_USE_FROM_UINT16)
//-----------------------------------------------------------------------------
// Write the decimal digits of HL at DE (DE goes past them; A, BC changed)
__asm
	.text
string_from_uint16_hl:
	ld bc,-10000
	call 1f
	ld bc,-1000
	call 1f
	ld bc,-100
	call 1f
	ld c,-10
	call 1f
	ld c,b
1:
	ld a,'0'-1
2:
	inc a
	add hl,bc
	jr c,2b
	sbc hl,bc
	ld (de),a
	inc de
	ret
__endasm;

//-----------------------------------------------------------------------------
// Create a zero-terminated string from a 16-bits unsigned integer
__NAKED void String_FromUInt16ZT(u16 value, c8* string)
{
	// value: (SP+2), string: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)
		ld e,(iy+4)
		ld d,(iy+5)
		call string_from_uint16_hl
		xor a
		ld (de),a
		ret
	__endasm;
}

//-----------------------------------------------------------------------------
// Create a string from a 16-bits unsigned integer
__NAKED void String_FromUInt16(u16 value, c8* string)
{
	// value: (SP+2), string: (SP+4)
	__asm
		ld iy,0
		add iy,sp
		ld l,(iy+2)
		ld h,(iy+3)
		ld e,(iy+4)
		ld d,(iy+5)
		jp string_from_uint16_hl
	__endasm;
}
#endif // (STRING_USE_FROM_UINT16)


#if (STRING_USE_FORMAT)

//-----------------------------------------------------------------------------
// Build a zero-terminated string from a format string and variable number of parameters
void String_FormatVA(c8* dest, const c8* format, va_list args)
{
	c8 str[16];
	const c8* ptr = format;
	while (*ptr != 0)
	{
		if (*ptr == '%')
		{
			ptr++;
			
			// Parse length
			u8 pad = STRINT_PAD_NONE;
			u8 len = 0;
			if (*ptr == '0')
			{
				pad = STRINT_PAD_ZERO;
				ptr++;
			}
			else if ((*ptr >= '1') && (*ptr <= '9'))
			{
				pad = STRINT_PAD_SPACE;
				len = *ptr - '0';
				ptr++;
			}
			while ((*ptr >= '0') && (*ptr <= '9'))
			{
				len *= 10;
				len += *ptr - '0';
				ptr++;
			}
			
			// Parse variable types
			switch (*ptr)
			{
				case '%':
					*dest++ = '%';
					break;

				// Signed integer decimal
				#if (STRING_USE_INT32)
				case 'I':
				case 'D':
				#endif
				case 'i':
				case 'd':
				{
					#if (STRING_USE_INT32)
					i32 val;
					if ((*ptr == 'I') || (*ptr == 'D'))
						val = (i32)va_arg(args, i32);
					else
						val = (i32)va_arg(args, int);
					#else
					i16 val = (i16)va_arg(args, int);
					#endif
					// Sign
					if (val < 0)
					{
						*dest++ = '-';
						val = -val;
					}
					// Build number string
					c8* ptr = str;
					*ptr = 0;
					u8 digit = 1;
					while (val >= 10)
					{
						*++ptr = '0' + (val % 10);
						val /= 10;
						digit++;
					}
					*++ptr = '0' + val;
					// Padding
					if (len > digit)
					{
						c8 padChr = (pad == STRINT_PAD_ZERO) ? '0' : ' ';
						for (u8 i = 0; i < len - digit; ++i)
							*dest++ = padChr;
					}
					// Copy digit string
					while (*ptr != 0)
						*dest++ = *ptr--;
					break;
				}				

				// Unsigned integer decimal
				#if (STRING_USE_INT32)
				case 'U':
				#endif
				case 'u':
					break;

				// Hexadecimal 32-bits integer
				#if (STRING_USE_INT32)
				case 'X':
				{
					if (len == 0)
						len = 8;
					u32 val = (u32)va_arg(args, u32);
					// Print_DrawHex32(val);
					if (len > 7)
						*dest++ = g_HexChar[(val >> 28) & 0xF];
					if (len > 6)
						*dest++ = g_HexChar[(val >> 24) & 0xF];
					if (len > 5)
						*dest++ = g_HexChar[(val >> 20) & 0xF];
					if (len > 4)
						*dest++ = g_HexChar[(val >> 16) & 0xF];
					if (len > 3)
						*dest++ = g_HexChar[(val >> 12) & 0xF];
					if (len > 2)
						*dest++ = g_HexChar[(val >> 8) & 0xF];
					if (len > 1)
						*dest++ = g_HexChar[(val >> 4) & 0xF];
					*dest++ = g_HexChar[val & 0xF];
					break;
				}
				#endif

				// Hexadecimal 16-bits integer
				case 'x':
				{
					if (len == 0)
						len = 4;
					u16 val = (u16)va_arg(args, unsigned int);
					if (len > 3)
						*dest++ = g_HexChar[(val >> 12) & 0xF];
					if (len > 2)
						*dest++ = g_HexChar[(val >> 8) & 0xF];
					if (len > 1)
						*dest++ = g_HexChar[(val >> 4) & 0xF];
					*dest++ = g_HexChar[val & 0xF];
					break;
				}

				// Character
				case 'c':
				{
					c8 val = (c8)va_arg(args, unsigned int);
					*dest++ = val;
					break;
				}

				// String
				case 's':
				{
					const c8* val = (const c8*)va_arg(args, const c8*);
					u8 len = String_Length(val);
					for (u8 i = 0; i < len; i++)
						*dest++ = *val++;
					break;
				}
			}
		}
		else
			*dest++ = *ptr;
		
		ptr++;
	}
	*dest = 0;
}

//-----------------------------------------------------------------------------
// Build a zero-terminated string from a format string and variable number of parameters
void String_Format(c8* dest, const c8* format, ...)
{
	va_list args;
	va_start(args, format);
	String_FormatVA(dest, format, args);
	va_end(args);
}

#endif // (STRING_USE_FORMAT)
