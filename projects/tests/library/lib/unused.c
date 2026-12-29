// An object that the program does not need: it is not linked
#include "boxes.h"

const u8 g_BoxUnused[4096] = { 1 };

void Box_Unused()
{
	g_BoxNum = g_BoxUnused[g_BoxNum];
}
