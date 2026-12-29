#include "msxgl.h"
#include "boxes.h"

u16 g_BoxNum = 1000;

void Box_Draw(u8 x, u8 y, u8 w, u8 h, c8 chr)
{
	for (u8 i = 0; i < h; ++i)
		for (u8 j = 0; j < w; ++j)
			Print_DrawCharAt(x + j, y + i, chr);
	g_BoxNum = Box_Sum(g_BoxNum, 1);
}
