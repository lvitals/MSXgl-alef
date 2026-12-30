// Test of File_Copy with MSX-DOS 2
#include "msxgl.h"
#include "dos.h"

bool File_Copy(const c8* src, const c8* dst);

const c8 g_Src[]  = "SRC.TMP";
const c8 g_Dst[]  = "DST.TMP";
const c8 g_Fill[] = "FILL.TMP";
const c8 g_NoDir[] = "NODIR\\DST.TMP"; // A directory that does not exist

#define HANDLES						70 // MSX-DOS 2 has 64

u8 g_Block[2048];
u8 g_Failed;

void Result(const c8* name, bool ok)
{
	DOS_StringOutput(name);
	DOS_StringOutput(ok ? " OK\r\n$" : " FAIL\r\n$");
	if (!ok)
		g_Failed++;
}

#define PATTERN(i)					(u8)((i) * 7 + ((i) >> 8) + 3)

bool Create(u16 size)
{
	for (u16 i = 0; i < size; ++i)
		g_Block[i] = PATTERN(i);
	u8 file = DOS_CreateHandle(g_Src, O_WRONLY, 0);
	if (file == HANDLE_INVALID)
		return FALSE;
	bool ok = (size == 0) || (DOS_WriteHandle(file, g_Block, size) == size);
	DOS_CloseHandle(file);
	return ok;
}

bool Exists(const c8* name)
{
	u8 file = DOS_OpenHandle(name, O_RDONLY);
	if (file == HANDLE_INVALID)
		return FALSE;
	DOS_CloseHandle(file);
	return TRUE;
}

// Tell if the copy has the data of Create, and nothing more
bool IsCopied(u16 size)
{
	Mem_Set(0, g_Block, sizeof(g_Block));
	u8 file = DOS_OpenHandle(g_Dst, O_RDONLY);
	if (file == HANDLE_INVALID)
		return FALSE;
	u16 read = DOS_ReadHandle(file, g_Block, sizeof(g_Block));
	DOS_CloseHandle(file);
	if (size == 0)
		return read == 0xFFFF; // End of file
	if (read != size)
		return FALSE;
	for (u16 i = 0; i < size; ++i)
		if (g_Block[i] != PATTERN(i))
			return FALSE;
	return TRUE;
}

bool CopySize(u16 size)
{
	return Create(size) && File_Copy(g_Src, g_Dst) && IsCopied(size);
}

void Fill()
{
	u8 file = DOS_CreateHandle(g_Fill, O_WRONLY, 0);
	for (u16 size = sizeof(g_Block); size >= 128; size >>= 1)
		while (DOS_WriteHandle(file, g_Block, size) == size) {}
	DOS_CloseHandle(file);
}

void main()
{
	DOS_StringOutput("MSXgl file tests\r\n$");
	DOS_Delete(g_Dst);
	DOS_Delete(g_Src);

	bool ret = File_Copy(g_Src, g_Dst);
	Result("no source: FALSE$", !ret);
	Result("no source: no copy$", !Exists(g_Dst));

	Result("0 bytes$", CopySize(0));
	Result("1 byte$", CopySize(1));
	Result("255 bytes$", CopySize(255));
	Result("256 bytes$", CopySize(256));
	Result("257 bytes$", CopySize(257));
	Result("2000 bytes$", CopySize(2000));

	ret = FALSE;
	loop (i, HANDLES)
		ret |= File_Copy(g_Src, g_NoDir);
	Result("no destination: FALSE$", !ret);
	Result("the files are closed$", CopySize(300));

	Create(2000);
	DOS_Delete(g_Dst);
	Fill();
	Result("disk full: FALSE$", !File_Copy(g_Src, g_Dst));
	DOS_Delete(g_Fill);
	Result("then a copy$", CopySize(2000));

	DOS_Delete(g_Src);
	DOS_Delete(g_Dst);
	DOS_StringOutput(g_Failed ? "FAILED\r\n$" : "ALL PASSED\r\n$");
}
