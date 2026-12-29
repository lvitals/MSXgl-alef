// Interface of the library
#pragma once
#include "core.h"

// Number of boxes drawn (a variable with an initial value)
extern u16 g_BoxNum;

// Draw a box of characters, with the print module of the program
void Box_Draw(u8 x, u8 y, u8 w, u8 h, c8 chr);

// Sum of two values, in assembly
u16 Box_Sum(u16 a, u16 b);

// Not used by the program
void Box_Unused();
