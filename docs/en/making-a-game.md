# Making a game

*[Português](../pt-BR/making-a-game.md)* · [Index](README.md)

* [A complete small game](#a-complete-small-game)
* [Game states](#game-states)
* [The frame](#the-frame)
* [50 and 60 Hz](#50-and-60-hz)
* [Input](#input)
* [Characters: the pawn module](#characters-the-pawn-module)
* [Physics and collision](#physics-and-collision)
* [Fixed-point movement and random numbers](#fixed-point-movement-and-random-numbers)
* [Menus](#menus)
* [Saving progress](#saving-progress)
* [Planning and release](#planning-and-release)

## A complete small game

A title screen and a ball moved with the cursor keys or joystick 1. It runs on
every MSX.

`Makefile`:

```make
NAME         = mygame
SRCS         = mygame.c
MODULES      = system bios vdp print input memory game/state
MACHINE      = 1
TARGET       = ROM_32K
CHECKVERSION = 1

ALEFC        ?= alefc
ALEFPREFIX   != $(ALEFC) --print-prefix
MSXGL        ?= $(ALEFPREFIX)/lib/msxgl
MSXBIN       ?= $(ALEFPREFIX)/bin/
include $(MSXGL)/msxgl.mk
```

`mygame.c`:

```c
#include "msxgl.h"
#include "game/state.h"

#include "font/font_mgl_sample8.h"

#define PLAYER_SPRITE	0
#define PLAYER_SPEED	2

// One 8x8 sprite pattern: a ball
const u8 g_PatBall[8] = { 0x3C, 0x7E, 0xFF, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C };

bool State_Title();
bool State_PlayInit();
bool State_Play();

u8 g_X, g_Y;
u8 g_PrevRow8 = 0xFF;

// Title screen: drawn once, then waits for SPACE
bool State_TitleInit()
{
	VDP_EnableDisplay(FALSE);
	VDP_SetColor(COLOR_BLACK);
	VDP_ClearVRAM();
	Print_SetTextFont(g_Font_MGL_Sample8, 1);
	Print_SetColor(COLOR_WHITE, COLOR_BLACK);
	Print_DrawTextAt(10, 10, "MY GAME");
	Print_DrawTextAt(8, 14, "PRESS SPACE");
	VDP_DisableSpritesFrom(0);
	VDP_EnableDisplay(TRUE);

	Game_SetState(State_Title);
	return TRUE;
}

bool State_Title()
{
	u8 row8 = Keyboard_Read(KEY_ROW(KEY_SPACE));
	if (IS_KEY_PUSHED(row8, g_PrevRow8, KEY_SPACE))
		Game_SetState(State_PlayInit);
	g_PrevRow8 = row8;
	return TRUE;
}

bool State_PlayInit()
{
	VDP_FillScreen_GM1(0);
	VDP_SetSpriteFlag(VDP_SPRITE_SIZE_8);
	VDP_LoadSpritePattern(g_PatBall, 0, 1);
	g_X = 124;
	g_Y = 92;
	VDP_SetSpriteSM1(PLAYER_SPRITE, g_X, g_Y, 0, COLOR_LIGHT_RED);
	VDP_DisableSpritesFrom(PLAYER_SPRITE + 1);

	Game_SetState(State_Play);
	return TRUE;
}

bool State_Play()
{
	// 1. Commit: the state computed in the previous frame, during the V-blank
	VDP_SetSpritePosition(PLAYER_SPRITE, g_X, g_Y);

	// 2. Read the inputs: keyboard and joystick 1
	u8 row8 = Keyboard_Read(8);
	u8 joy = Joystick_Read(JOY_PORT_1);

	// 3. Compute the next frame
	if (IS_KEY_PRESSED(row8, KEY_LEFT) || IS_JOY_PRESSED(joy, JOY_INPUT_DIR_LEFT))
		if (g_X >= PLAYER_SPEED) g_X -= PLAYER_SPEED;
	if (IS_KEY_PRESSED(row8, KEY_RIGHT) || IS_JOY_PRESSED(joy, JOY_INPUT_DIR_RIGHT))
		if (g_X <= 248 - PLAYER_SPEED) g_X += PLAYER_SPEED;
	if (IS_KEY_PRESSED(row8, KEY_UP) || IS_JOY_PRESSED(joy, JOY_INPUT_DIR_UP))
		if (g_Y >= PLAYER_SPEED) g_Y -= PLAYER_SPEED;
	if (IS_KEY_PRESSED(row8, KEY_DOWN) || IS_JOY_PRESSED(joy, JOY_INPUT_DIR_DOWN))
		if (g_Y <= 184 - PLAYER_SPEED) g_Y += PLAYER_SPEED;

	if (Keyboard_IsKeyPressed(KEY_ESC))
		Game_SetState(State_TitleInit);
	return TRUE;
}

void main()
{
	BIOS_SetKeyClick(FALSE);
	Game_SetState(State_TitleInit);
	Game_Start(VDP_MODE_SCREEN1, FALSE);
	BIOS_Exit(0);
}
```

## Game states

`game/state` gives the skeleton of a game. Each state is a function called
once per frame:

```c
bool State_Play()
{
	/* one frame */
	return TRUE;    // the frame is finished
}
```

* Return `TRUE` to end the frame. Return `FALSE` to run the current state
  function again at once, without waiting: useful after `Game_SetState()` in an
  initialization state. A state that always returns `FALSE` hangs the game.
* `Game_SetState(f)` changes the state from the next call.
  `Game_RestoreState()` goes back to the previous one, which suits a pause.
* `Game_Start(mode, FALSE)` sets the screen mode, installs the interrupt and
  loops until `Game_Exit()`. The second parameter is kept for source
  compatibility: `VIDEO_FREQ` decides the frequency.
* `Game_SetVSyncCallback(f)` calls `f` at each frame, in the interrupt. It is
  the place for the music.

A usual set is: initialize title → title → initialize level → play → pause /
game over. The loading states turn the display off, fill the VRAM and turn it
on again.

For objects such as enemies, `fsm` offers states with `Begin`, `Update` and
`End` functions. It has one global machine, so for many objects store a state
number in each structure and use a `switch`.

## The frame

The VDP draws the picture line by line. Writing sprites or tiles while those
lines are being drawn causes flicker, cut sprites and misaligned layers. The
rule is **commit, then compute**:

```
V-blank ──► 1. send to the VDP what was prepared (sprites, registers, tiles)
            2. read the inputs
            3. compute the next frame, in RAM
            4. wait for the next V-blank
```

* **Commit first.** The V-blank is short: about 70 lines at 60 Hz and 121 at
  50 Hz with a 192-line screen. Game logic easily takes longer.
* **Always wait for a new V-blank.** `Game_WaitVSync()` does so: an iteration
  that is too long loses a frame but never writes in the middle of the picture.
  If you write your own wait, compare a counter:

```c
volatile u8 g_VBlankCount = 0;

void VBlankHook() { g_VBlankCount++; }      // BIOS_SetHookCallback(H_TIMI, VBlankHook);

void WaitVBlank()
{
	u8 count = g_VBlankCount;
	while (g_VBlankCount == count) {}
}
```

* Mark every variable shared with an interrupt `volatile`.
* Publish related things from the same frame together: the scroll position, the
  sprites compensated by it, all layers of a character.

[Performance](performance-and-debugging.md) has the budget in cycles.

## 50 and 60 Hz

MSX machines run at 50 or 60 frames per second. `VIDEO_FREQ` in the Makefile
chooses the policy:

| Value | Effect |
|---|---|
| `AUTO` | keeps the machine's frequency (default) |
| `50HZ`, `60HZ` | sets the VDP to it on MSX2 and later |

An MSX1 has no register for this, so its frequency cannot be changed.
`Sys_Is50Hz()` and `Sys_Is60Hz()` give the frequency in effect, once
`VDP_SetMode()` has run. The option concerns only the number of frames, not
the PAL or NTSC color standard.

By default (`GAME_USE_SYNC_50HZ`) the `game/state` module skips one interrupt
in six on 60 Hz machines. The game logic and the V-sync callback therefore run
50 times per second everywhere: the game and its music have one speed, at the
price of a slightly less regular movement at 60 Hz.

To use all 60 frames, accumulate time and move in fixed steps:

```c
g_Accumulator += 60;                        // 60 units of movement per second
while (g_Accumulator >= frequency)          // 50 or 60
{
	g_Accumulator -= frequency;
	g_Position++;
}
```

## Input

### Keyboard

The keyboard is a matrix of rows; a bit at 0 is a pressed key. Reading a row
once and testing several keys is cheaper than one call per key:

```c
u8 row8 = Keyboard_Read(8);                      // SPACE, HOME, INS, DEL, cursor keys
if (IS_KEY_PRESSED(row8, KEY_RIGHT)) { ... }     // held
if (IS_KEY_PUSHED(row8, prevRow8, KEY_SPACE)) { ... } // just pressed
prevRow8 = row8;

if (Keyboard_IsKeyPressed(KEY_ESC)) { ... }      // any single key
```

`KEY_ROW(KEY_ESC)` gives the row of a key. Many keyboards cannot detect every
combination of three keys, so test the ones your game needs.

### Joystick

```c
u8 joy = Joystick_Read(JOY_PORT_1);
if (IS_JOY_PRESSED(joy, JOY_INPUT_DIR_LEFT)) { ... }
if (IS_JOY_PRESSED(joy, JOY_INPUT_TRIGGER_A)) { ... }
```

With `input` in `MODULES`, `Keyboard_ReadAsJoystick()` returns the keyboard in
the joystick format, so one routine handles both.

### Other devices

`input_manager` detects clicks, holds and double clicks. `mouse` and
`device/` cover the mouse, paddles, light guns, Mega Drive pads (JoyMega) and
the Ninja Tap multi-player adapter. `joystick`, `keyboard` and `mouse` are
also separate, smaller alternatives to `input`: choose either `input` or
those modules, not both.

## Characters: the pawn module

`game/pawn` handles a character made of several sprite layers, its animation,
movement and collision. The data are constant tables:

```c
#include "game/pawn.h"

const Pawn_Sprite g_Layers[] =
{//   X  Y  Pattern Color            Flag
	{ 0, 0, 0,      COLOR_BLACK,     PAWN_SPRITE_BLEND },
	{ 0, 0, 4,      COLOR_WHITE,     0 },
	{ 0, 0, 8,      COLOR_LIGHT_RED, 0 },
};

const Pawn_Frame g_FramesMove[] =
{//   Pattern Duration Event
	{ 0*16,   4,       NULL },
	{ 1*16,   4,       NULL },
};

enum { ACTION_MOVE = 0 };
const Pawn_Action g_Actions[] =
{//   Frames        Number                  Loop  Interruptible
	{ g_FramesMove, numberof(g_FramesMove), TRUE, TRUE },
};

Pawn g_Player;
```

Set it up once, then each frame publish the previous result and prepare the
next:

```c
Pawn_Initialize(&g_Player, g_Layers, numberof(g_Layers), 0, g_Actions);
Pawn_SetPosition(&g_Player, 16, 16);

// each frame
Pawn_CommitDraw(&g_Player);             // right after the V-blank: one transfer
...
Pawn_SetAction(&g_Player, ACTION_MOVE);
Pawn_SetMovement(&g_Player, dx, dy);
Pawn_Update(&g_Player);
Pawn_PrepareDraw(&g_Player);            // in RAM, for the next frame
```

`Pawn_Draw()` does both steps at once, for a small game in which it runs just
after the V-blank. `Pawn_Update()` with collisions is expensive: about 100
scanlines in the `s_game` sample.

An action that does not loop is followed by action 0. To choose another one, build
with `PAWN_USE_DEFAULT_ACTION=TRUE` and give a function that returns its number,
after `Pawn_Initialize()`:

```c
u8 AfterAction() { return g_Moving ? ACTION_MOVE : ACTION_IDLE; }

Pawn_SetDefaultAction(&g_Player, AfterAction);
```

`s_game` uses it at the end of the landing.
This option changes the engine: see [engine options](build-system.md#engine-options).

### Shapes, shading and turning around

* `Pawn_LoadShapes(data, frames, table, flags)` loads 16×16 frames into a
  sprite pattern table.
* **Turning around**: load the frames twice, the second time with
  `PAWN_SHAPE_MIRROR` into another table, and choose it with
  `VDP_SetSpritePatternTable()` right after the V-blank. That table is global:
  it suits a screen in which all the sprites belong to it. Otherwise, load the
  mirrored shapes under other pattern numbers.
* **Shading**: `Pawn_SetColorBlend()` alternates two shapes of the `BLEND`
  layer at each frame, which blinks on a display without persistence.
  `PAWN_SHAPE_SHADE` with `Pawn_SetColorShade()` gives a steady dither instead.

## Physics and collision

```c
void OnPhysics(u8 event, u8 tile)
{
	switch (event)
	{
	case PAWN_PHYSICS_COL_DOWN: g_Jumping = FALSE; break;                  // landed
	case PAWN_PHYSICS_COL_UP:   g_VelocityY = 0; break;                    // hit its head
	case PAWN_PHYSICS_FALL:     g_Jumping = TRUE; g_VelocityY = 0; break;  // no ground
	case PAWN_PHYSICS_BORDER_RIGHT: g_NextRoom = TRUE; break;
	}
}

bool OnCollision(u8 tile) { return tile < 8; }      // TRUE: this tile is solid

Pawn_InitializePhysics(&g_Player, OnPhysics, OnCollision, 16, 16);
```

The module tests the tiles under the character. Order your tileset so that one
comparison tells the solid tiles.

| Library option | MSX1 | MSX2 and later |
|---|---|---|
| where the tile map is read (`PAWN_TILEMAP_SRC`) | the screen, in VRAM | RAM, given by `Pawn_SetTileMap(map)` |
| map size (`PAWN_TILEMAP_WIDTH` × `_HEIGHT`) | 32 × 24 | 32 × 27 |
| lowest line (`PAWN_BORDER_MAX_Y`) | 191 | 211 |
| borders that block | up, left | all |
| borders that send an event | down, right | all |

On MSX2, forgetting `Pawn_SetTileMap()` makes the character collide with
random memory. To change these options, see
[engine options](build-system.md#engine-options).

For sprite against sprite, compare rectangles in your own code. The VDP's
collision flag only says that two sprites overlap somewhere.

## Fixed-point movement and random numbers

A Z80 has no multiplication or floating point. For speeds below one pixel, use
a fixed-point position:

```c
i16 g_PosX = 100 << 4;          // Q12.4: 1/16 of a pixel
i16 g_VelX = 24;                // 1.5 pixel per frame
g_PosX += g_VelX;
u8 x = (u8)(g_PosX >> 4);
```

`fixed_point.h` has macros for the usual formats. `engine/content/mathtable`
has sine and cosine tables, among others.

`Math_GetRandom8()` and `Math_GetRandom16()` give random numbers. Seed them
with `Math_SetRandomSeed16()` from the time the player takes to press a key.
The same seed gives the same level again, a cheap way to store many levels.

## Menus

`game/menu` displays pages described by tables:

```c
const MenuItem g_Main[] =
{
	{ "Start",   MENU_ITEM_ACTION, Action_Start, 1 },
	{ "Options", MENU_ITEM_GOTO,   NULL, PAGE_OPTIONS },
	{ "Music",   MENU_ITEM_BOOL,   &g_MusicOn, 0 },
	{ "Lives",   MENU_ITEM_INT,    &g_Lives, 0 },
};
const Menu g_Menus[] = { { "MAIN", g_Main, numberof(g_Main), NULL }, ... };

Menu_Initialize(g_Menus);
Menu_Display(0);
// each frame
Menu_Update();
```

An action receives the operation (`MENU_ACTION_SET`, `GET`, `INC`, `DEC`) and
the value of the item. `Menu_SetInputCallback()`, `Menu_SetDrawCallback()` and
`Menu_SetEventCallback()` replace the input, the drawing and the sounds. See
`s_menu`. For point-and-click adventures and slide shows, see `game/sequence`.

## Saving progress

| Medium | Module | Capacity |
|---|---|---|
| password | `crypt` | what fits in a readable code; every machine |
| clock memory | `clock`: `RTC_SaveData()`, `RTC_SaveDataSigned()` | 6 bytes; MSX2 and later |
| PAC / FM-PAC cartridge | `device/pac` | 8 pages of SRAM |
| disk | `tool/disk_save` with `dos` | files `GAME00.SAV`, `GAME01.SAV`... |

Always offer the password or a game without saves: many players have neither
disk nor PAC. A ROM that uses the disk needs `DELAYBOOT = 1`, which starts it
after the disk system. `APPSIGN = 1` with your own `APPCOMPANY` and `APPID`
marks the data as yours. The sample is `s_save`.

`game/bitfield` stores quest flags, one bit each, ready to be saved.

## Planning and release

Decide first, since the rest depends on it:

1. **Machine.** MSX1 reaches every machine. MSX2 brings the palette, bitmap
   modes, VDP commands and sprites with one color per line.
2. **Format.** `ROM_32K` for a small game, `ROM_ASCII8` or
   `ROM_KONAMI_SCC` for one with much data.
   See [Architecture](architecture.md#choosing-a-format).
3. **Screen mode**, and a tile, pattern and sprite budget per scene.
4. **Music player**, with the composer: each uses its own tracker.

Before releasing:

- [ ] 50 Hz and 60 Hz, and on more than one emulator
- [ ] a real MSX, if possible
- [ ] the minimum machine, and `CHECKVERSION = 1`
- [ ] a machine with a disk drive (less free RAM) and one without
- [ ] keyboard and joystick, in both ports if you offer two players
- [ ] an expanded slot, slot 1 and slot 2
- [ ] no flicker when the busiest scene runs
- [ ] own `APPCOMPANY` and `APPID`; credits for every asset you use
- [ ] a clean build: `make clean && make`
