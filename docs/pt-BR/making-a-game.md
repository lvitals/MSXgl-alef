# Criando um jogo

*[English](../en/making-a-game.md)* · [Índice](README.md)

* [Um jogo pequeno e completo](#um-jogo-pequeno-e-completo)
* [Estados do jogo](#estados-do-jogo)
* [O quadro](#o-quadro)
* [50 e 60 Hz](#50-e-60-hz)
* [Entrada](#entrada)
* [Personagens: o módulo pawn](#personagens-o-módulo-pawn)
* [Física e colisão](#física-e-colisão)
* [Ponto fixo e números aleatórios](#ponto-fixo-e-números-aleatórios)
* [Menus](#menus)
* [Gravar o progresso](#gravar-o-progresso)
* [Planejamento e lançamento](#planejamento-e-lançamento)

## Um jogo pequeno e completo

Uma tela de título e uma bola movida pelas setas ou pelo joystick 1. Roda em
qualquer MSX.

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

// Um padrão de sprite 8x8: uma bola
const u8 g_PatBall[8] = { 0x3C, 0x7E, 0xFF, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C };

bool State_Title();
bool State_PlayInit();
bool State_Play();

u8 g_X, g_Y;
u8 g_PrevRow8 = 0xFF;

// Tela de título: desenhada uma vez, depois espera ESPAÇO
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
	// 1. Publica, no V-blank, o estado calculado no quadro anterior
	VDP_SetSpritePosition(PLAYER_SPRITE, g_X, g_Y);

	// 2. Lê a entrada: teclado e joystick 1
	u8 row8 = Keyboard_Read(8);
	u8 joy = Joystick_Read(JOY_PORT_1);

	// 3. Calcula o próximo quadro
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

## Estados do jogo

`game/state` dá o esqueleto do jogo. Cada estado é uma função chamada uma vez
por quadro:

```c
bool State_Play()
{
	/* um quadro */
	return TRUE;    // o quadro terminou
}
```

* Retorne `TRUE` para encerrar o quadro. `FALSE` executa de novo a função do
  estado atual, na hora, sem esperar: útil depois de `Game_SetState()` num
  estado de inicialização. Um estado que sempre retorna `FALSE` trava o jogo.
* `Game_SetState(f)` muda o estado a partir da próxima chamada.
  `Game_RestoreState()` volta ao anterior, o que serve para a pausa.
* `Game_Start(modo, FALSE)` seleciona o modo de tela, instala a interrupção e
  repete até `Game_Exit()`. O segundo parâmetro existe por compatibilidade de
  fonte: quem decide a frequência é `VIDEO_FREQ`.
* `Game_SetVSyncCallback(f)` chama `f` a cada quadro, na interrupção. É o lugar
  da música.

Um conjunto comum: inicializa título → título → inicializa fase → jogo → pausa /
fim de jogo. Os estados de carga apagam a tela, preenchem a VRAM e a religam.

Para objetos como inimigos, `fsm` oferece estados com funções `Begin`, `Update`
e `End`. A máquina é única e global; para muitos objetos, guarde um número de
estado em cada estrutura e use um `switch`.

## O quadro

O VDP desenha a imagem linha por linha. Escrever sprites ou tiles enquanto essas
linhas são desenhadas causa cintilação, sprites cortados e camadas desalinhadas.
A regra é **publicar primeiro, calcular depois**:

```
V-blank ──► 1. envia ao VDP o que foi preparado (sprites, registradores, tiles)
            2. lê a entrada
            3. calcula o próximo quadro, em RAM
            4. espera o próximo V-blank
```

* **Publique primeiro.** O V-blank é curto: cerca de 70 linhas em 60 Hz e 121 em
  50 Hz, numa tela de 192 linhas. A lógica do jogo passa disso com facilidade.
* **Espere sempre um V-blank novo.** `Game_WaitVSync()` faz isso: uma iteração
  longa demais perde um quadro, mas nunca escreve no meio da imagem. Se escrever
  a sua própria espera, compare um contador:

```c
volatile u8 g_VBlankCount = 0;

void VBlankHook() { g_VBlankCount++; }      // BIOS_SetHookCallback(H_TIMI, VBlankHook);

void WaitVBlank()
{
	u8 count = g_VBlankCount;
	while (g_VBlankCount == count) {}
}
```

* Declare `volatile` toda variável compartilhada com uma interrupção.
* Publique juntos os dados do mesmo quadro: a posição do scroll, os sprites
  compensados por ela, todas as camadas de um personagem.

O orçamento em ciclos está em [Desempenho](performance-and-debugging.md).

## 50 e 60 Hz

Os MSX trabalham a 50 ou 60 quadros por segundo. `VIDEO_FREQ`, no Makefile,
escolhe a política:

| Valor | Efeito |
|---|---|
| `AUTO` | mantém a frequência da máquina (padrão) |
| `50HZ`, `60HZ` | programa o VDP com ela, no MSX2 em diante |

O MSX1 não tem registrador para isso: a frequência dele não muda.
`Sys_Is50Hz()` e `Sys_Is60Hz()` informam a frequência efetiva, depois de
`VDP_SetMode()`. A opção trata só da quantidade de quadros, não do padrão de cor
PAL ou NTSC. PAL-M é uma máquina de 60 Hz e PAL-N, de 50 Hz.

Por padrão (`GAME_USE_SYNC_50HZ`), o módulo `game/state` pula uma interrupção em
cada seis nas máquinas de 60 Hz. A lógica do jogo e o callback de V-sync rodam
então 50 vezes por segundo em todas: jogo e música têm uma velocidade só, ao
preço de um movimento um pouco menos regular em 60 Hz.

Para usar todos os 60 quadros, acumule o tempo e mova em passos fixos:

```c
g_Accumulator += 60;                        // 60 unidades de movimento por segundo
while (g_Accumulator >= frequency)          // 50 ou 60
{
	g_Accumulator -= frequency;
	g_Position++;
}
```

## Entrada

### Teclado

O teclado é uma matriz de linhas; um bit em 0 é uma tecla apertada. Ler a linha
uma vez e testar várias teclas custa menos que uma chamada por tecla:

```c
u8 row8 = Keyboard_Read(8);                      // ESPAÇO, HOME, INS, DEL, setas
if (IS_KEY_PRESSED(row8, KEY_RIGHT)) { ... }     // segurada
if (IS_KEY_PUSHED(row8, prevRow8, KEY_SPACE)) { ... } // acabou de ser apertada
prevRow8 = row8;

if (Keyboard_IsKeyPressed(KEY_ESC)) { ... }      // uma tecla qualquer
```

`KEY_ROW(KEY_ESC)` dá a linha de uma tecla. Muitos teclados não detectam toda
combinação de três teclas: teste as que o seu jogo usa.

### Joystick

```c
u8 joy = Joystick_Read(JOY_PORT_1);
if (IS_JOY_PRESSED(joy, JOY_INPUT_DIR_LEFT)) { ... }
if (IS_JOY_PRESSED(joy, JOY_INPUT_TRIGGER_A)) { ... }
```

Com `input` em `MODULES`, `Keyboard_ReadAsJoystick()` devolve o teclado no
formato do joystick, e uma só rotina trata os dois.

### Outros dispositivos

`input_manager` detecta clique, segurar e clique duplo. `mouse` e `device/`
atendem mouse, paddles, pistolas de luz, controles de Mega Drive (JoyMega) e o
adaptador Ninja Tap para vários jogadores. `joystick`, `keyboard` e `mouse` são
também alternativas menores e separadas ao `input`: escolha o `input` ou esses
módulos, não os dois.

## Personagens: o módulo pawn

`game/pawn` cuida de um personagem feito de várias camadas de sprites: animação,
movimento e colisão. Os dados são tabelas constantes:

```c
#include "game/pawn.h"

const Pawn_Sprite g_Layers[] =
{//   X  Y  Padrão  Cor              Opção
	{ 0, 0, 0,      COLOR_BLACK,     PAWN_SPRITE_BLEND },
	{ 0, 0, 4,      COLOR_WHITE,     0 },
	{ 0, 0, 8,      COLOR_LIGHT_RED, 0 },
};

const Pawn_Frame g_FramesMove[] =
{//   Padrão  Duração  Evento
	{ 0*16,   4,       NULL },
	{ 1*16,   4,       NULL },
};

enum { ACTION_MOVE = 0 };
const Pawn_Action g_Actions[] =
{//   Quadros       Quantidade              Repete Interrompível
	{ g_FramesMove, numberof(g_FramesMove), TRUE,  TRUE },
};

Pawn g_Player;
```

Inicialize uma vez; a cada quadro, publique o resultado anterior e prepare o
próximo:

```c
Pawn_Initialize(&g_Player, g_Layers, numberof(g_Layers), 0, g_Actions);
Pawn_SetPosition(&g_Player, 16, 16);

// a cada quadro
Pawn_CommitDraw(&g_Player);             // logo após o V-blank: uma transferência
...
Pawn_SetAction(&g_Player, ACTION_MOVE);
Pawn_SetMovement(&g_Player, dx, dy);
Pawn_Update(&g_Player);
Pawn_PrepareDraw(&g_Player);            // em RAM, para o próximo quadro
```

`Pawn_Draw()` faz os dois passos de uma vez, para um jogo pequeno em que rode
logo após o V-blank. `Pawn_Update()` com colisões é caro: cerca de 100 linhas de
varredura no sample `s_game`.

Depois de uma ação sem repetição vem a ação 0. Para escolher outra, monte com
`PAWN_USE_DEFAULT_ACTION=TRUE` e informe uma função que devolve o número dela,
depois de `Pawn_Initialize()`:

```c
u8 AfterAction() { return g_Moving ? ACTION_MOVE : ACTION_IDLE; }

Pawn_SetDefaultAction(&g_Player, AfterAction);
```

O `s_game` a usa ao fim do pouso.
Essa opção muda o engine: veja [opções do engine](build-system.md#opções-do-engine).

### Formas, sombreamento e virar o personagem

* `Pawn_LoadShapes(dados, quadros, tabela, opções)` carrega quadros de 16×16
  numa tabela de padrões de sprite.
* **Virar**: carregue os quadros duas vezes, a segunda com `PAWN_SHAPE_MIRROR`
  em outra tabela, e escolha com `VDP_SetSpritePatternTable()` logo após o
  V-blank. A tabela é global: serve quando todos os sprites da tela pertencem a
  ela. Caso contrário, carregue as formas espelhadas em outros números de
  padrão.
* **Sombreamento**: `Pawn_SetColorBlend()` alterna duas formas da camada `BLEND`
  a cada quadro, o que pisca em telas sem persistência. `PAWN_SHAPE_SHADE` com
  `Pawn_SetColorShade()` dá um pontilhado fixo no lugar.

## Física e colisão

```c
void OnPhysics(u8 event, u8 tile)
{
	switch (event)
	{
	case PAWN_PHYSICS_COL_DOWN: g_Jumping = FALSE; break;                  // pousou
	case PAWN_PHYSICS_COL_UP:   g_VelocityY = 0; break;                    // bateu a cabeça
	case PAWN_PHYSICS_FALL:     g_Jumping = TRUE; g_VelocityY = 0; break;  // sem chão
	case PAWN_PHYSICS_BORDER_RIGHT: g_NextRoom = TRUE; break;
	}
}

bool OnCollision(u8 tile) { return tile < 8; }      // TRUE: este tile é sólido

Pawn_InitializePhysics(&g_Player, OnPhysics, OnCollision, 16, 16);
```

O módulo testa os tiles sob o personagem. Ordene o seu conjunto de tiles para
que uma comparação separe os sólidos.

| Opção da biblioteca | MSX1 | MSX2 em diante |
|---|---|---|
| de onde lê o mapa (`PAWN_TILEMAP_SRC`) | da tela, na VRAM | da RAM, dada por `Pawn_SetTileMap(mapa)` |
| tamanho do mapa (`PAWN_TILEMAP_WIDTH` × `_HEIGHT`) | 32 × 24 | 32 × 27 |
| última linha (`PAWN_BORDER_MAX_Y`) | 191 | 211 |
| bordas que bloqueiam | cima, esquerda | todas |
| bordas que geram evento | baixo, direita | todas |

No MSX2, esquecer `Pawn_SetTileMap()` faz o personagem colidir com memória
aleatória. Para mudar essas opções, veja
[opções do engine](build-system.md#opções-do-engine).

Para sprite contra sprite, compare retângulos no seu código. O indicador de
colisão do VDP só diz que dois sprites se sobrepõem em algum lugar.

## Ponto fixo e números aleatórios

O Z80 não tem multiplicação nem ponto flutuante. Para velocidades abaixo de um
pixel, use posição em ponto fixo:

```c
i16 g_PosX = 100 << 4;          // Q12.4: 1/16 de pixel
i16 g_VelX = 24;                // 1,5 pixel por quadro
g_PosX += g_VelX;
u8 x = (u8)(g_PosX >> 4);
```

`fixed_point.h` tem macros para os formatos usuais. `engine/content/mathtable`
tem tabelas de seno e cosseno, entre outras.

`Math_GetRandom8()` e `Math_GetRandom16()` dão números aleatórios. Alimente-os
com `Math_SetRandomSeed16()` usando o tempo que o jogador leva para apertar uma
tecla. A mesma semente repete a mesma fase: um jeito barato de guardar muitas
fases.

## Menus

`game/menu` mostra páginas descritas por tabelas:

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
// a cada quadro
Menu_Update();
```

Uma ação recebe a operação (`MENU_ACTION_SET`, `GET`, `INC`, `DEC`) e o valor do
item. `Menu_SetInputCallback()`, `Menu_SetDrawCallback()` e
`Menu_SetEventCallback()` trocam a entrada, o desenho e os sons. Veja o
`s_menu`. Para aventuras de apontar e clicar, veja `game/sequence`.

## Gravar o progresso

| Meio | Módulo | Capacidade |
|---|---|---|
| senha | `crypt` | o que couber num código legível; em toda máquina |
| memória do relógio | `clock`: `RTC_SaveData()`, `RTC_SaveDataSigned()` | 6 bytes; MSX2 em diante |
| cartucho PAC / FM-PAC | `device/pac` | 8 páginas de SRAM |
| disco | `tool/disk_save` com `dos` | arquivos `GAME00.SAV`, `GAME01.SAV`... |

Ofereça sempre a senha ou um jogo sem gravação: muitos jogadores não têm disco
nem PAC. Uma ROM que usa o disco precisa de `DELAYBOOT = 1`, que a inicia depois
do sistema de disco. `APPSIGN = 1`, com `APPCOMPANY` e `APPID` próprios, marca os
dados como seus. O sample é o `s_save`.

`game/bitfield` guarda indicadores de missão, um bit cada, prontos para gravar.

## Planejamento e lançamento

Decida antes, porque o resto depende disso:

1. **Máquina.** O MSX1 alcança todas. O MSX2 traz paleta, modos bitmap, comandos
   do VDP e sprites com uma cor por linha.
2. **Formato.** `ROM_32K` para um jogo pequeno; `ROM_ASCII8` ou `ROM_KONAMI_SCC`
   para um com muitos dados. Veja [Arquitetura](architecture.md#escolher-o-formato).
3. **Modo de tela**, com um limite de tiles, padrões e sprites por cena.
4. **Player de música**, junto com o compositor: cada um usa o seu tracker.

Antes de lançar:

- [ ] 50 Hz e 60 Hz, em mais de um emulador
- [ ] um MSX real, se possível
- [ ] a máquina mínima, e `CHECKVERSION = 1`
- [ ] uma máquina com drive (menos RAM livre) e uma sem
- [ ] teclado e joystick, nas duas portas se houver dois jogadores
- [ ] slot expandido, slot 1 e slot 2
- [ ] sem cintilação na cena mais carregada
- [ ] `APPCOMPANY` e `APPID` próprios; créditos de todo recurso usado
- [ ] build limpo: `make clean && make`
