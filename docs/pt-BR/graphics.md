# Gráficos

*[English](../en/graphics.md)* · [Índice](README.md)

## Modos de tela

| BASIC | Constante | Tamanho | Cores | Sprites | Máquina |
|---|---|---|---|---|---|
| SCREEN 0 | `VDP_MODE_SCREEN0` | texto 40×24 | 2 | não tem | MSX1 |
| SCREEN 1 | `VDP_MODE_SCREEN1` | 32×24 tiles | 2 por grupo de 8 tiles | modo 1 | MSX1 |
| SCREEN 2 | `VDP_MODE_SCREEN2` | 32×24 tiles, 256 por terço | 2 por linha do tile | modo 1 | MSX1 |
| SCREEN 3 | `VDP_MODE_SCREEN3` | 64×48 blocos | 16 | modo 1 | MSX1 |
| SCREEN 0, 80 colunas | `VDP_MODE_SCREEN0_W80` | 80 colunas | 2, e 2 piscantes | não tem | MSX2 |
| SCREEN 4 | `VDP_MODE_SCREEN4` | como a SCREEN 2 | 2 por linha do tile | modo 2 | MSX2 |
| SCREEN 5 | `VDP_MODE_SCREEN5` | bitmap 256×212 | 16 de 512 | modo 2 | MSX2 |
| SCREEN 6 | `VDP_MODE_SCREEN6` | bitmap 512×212 | 4 de 512 | modo 2 | MSX2 |
| SCREEN 7 | `VDP_MODE_SCREEN7` | bitmap 512×212 | 16 de 512 | modo 2 | MSX2 |
| SCREEN 8 | `VDP_MODE_SCREEN8` | bitmap 256×212 | 256 | modo 2 | MSX2 |
| SCREEN 10, 11, 12 | `VDP_MODE_SCREEN10`... | bitmap 256×212 | YJK | modo 2 | MSX2+ |

A maioria dos jogos de ação usa SCREEN 2 (MSX1) ou SCREEN 4 ou 5 (MSX2). Com
tiles, 768 bytes mudam a tela inteira. Um bitmap ocupa 27 KB por página da
SCREEN 5, mas desenha com os comandos do VDP.

## Trocar de tela sem lixo

`VDP_SetMode()` liga a exibição na hora, e mostra o conteúdo antigo da VRAM no
modo novo. `VDP_SetModeHidden()` a deixa apagada:

```c
VDP_SetModeHidden(VDP_MODE_SCREEN2);
VDP_SetColor(COLOR_BLACK);          // a borda já aparece
VDP_ClearVRAM();
/* carrega padrões, cores, layout, sprites */
VDP_EnableDisplay(TRUE);
```

Chamar `VDP_EnableDisplay(FALSE)` *antes* de `VDP_SetMode()` não resolve: a troca
de modo religa a exibição.

## Memória de vídeo

O Z80 não endereça a VRAM; passa pelo VDP:

| Função | Uso |
|---|---|
| `VDP_WriteVRAM(src, low, high, n)` | RAM ou ROM para VRAM |
| `VDP_ReadVRAM(low, high, dst, n)` | VRAM para RAM |
| `VDP_FillVRAM(value, low, high, n)` | preenche |
| `VDP_Poke(value, low, high)`, `VDP_Peek(low, high)` | um byte |
| `..._16K(...)` | o mesmo com endereço de 14 bits, mais rápido |

`low` é o endereço de 16 bits e `high`, o 17º bit (0 nos primeiros 64 KB; o MSX1
o ignora). As tabelas atuais estão em variáveis como `g_ScreenLayoutLow`,
`g_ScreenPatternLow`, `g_ScreenColorLow` e `g_SpriteAttributeLow`, cada uma com o
seu `...High`.

`VDP_SetLayoutTable()`, `VDP_SetPatternTable()`, `VDP_SetColorTable()`,
`VDP_SetSpritePatternTable()` e `VDP_SetSpriteAttributeTable()` as movem, nos
alinhamentos que o VDP exige de cada uma. Os padrões são as constantes
`VDP_G1_ADDR_*`, `VDP_G2_ADDR_*`... do `vdp.h`.

## Tiles (SCREEN 1, 2 e 4)

* **Padrões**: o desenho de cada tile, 8 bytes, um bit por pixel.
* **Cores**: em SCREEN 2 e 4, 8 bytes por tile: frente e fundo de cada linha. Em
  SCREEN 1, um byte para 8 tiles.
* **Layout** (name table): 768 bytes, o número do tile de cada célula.

```c
VDP_LoadPattern_GM2(g_Patterns, 94, 0);     // 94 tiles a partir do 0, nos 3 terços
VDP_LoadColor_GM2(g_Colors, 94, 0);
VDP_WriteLayout_GM2(g_Map, 0, 0, 32, 24);   // um retângulo do mapa
VDP_FillLayout_GM2(0, 0, 22, 32, 2);        // limpa duas linhas
VDP_Poke_GM2(x, y, tile);                   // uma célula
```

SCREEN 2 e 4 são três terços independentes de 8 linhas, cada um com 256 tiles.
`VDP_LoadBankPattern_GM2()` e `VDP_LoadBankColor_GM2()` carregam um terço, para
até 768 tiles diferentes na tela. Durante o jogo, mude só as células que mudam:
um layout inteiro nem sempre cabe num V-blank.

## Sprites

32 sprites, de 8×8 ou 16×16 pixels, com ampliação opcional de duas vezes:

```c
VDP_SetSpriteFlag(VDP_SPRITE_SIZE_16);
VDP_LoadSpritePattern(g_Shapes, 0, 4 * SHAPE_NUM);  // uma forma 16x16 são 4 padrões
```

| | Modo 1 (SCREEN 1–3) | Modo 2 (SCREEN 4–12) |
|---|---|---|
| sprites por linha | 4 | 8 |
| cor | uma por sprite | uma por linha do sprite |
| definir | `VDP_SetSpriteSM1(id, x, y, shape, color)` | `VDP_SetSpriteExUniColor(...)`, `VDP_SetSpriteExMultiColor(...)` |
| fim da lista (Y) | 208 (`VDP_SPRITE_DISABLE_SM1`) | 216 (`VDP_SPRITE_DISABLE_SM2`) |

* Em 16×16, os números de forma são múltiplos de 4.
* `VDP_SetSpritePosition()` e `VDP_SetSpritePattern()` mudam um atributo.
* `VDP_GetSpritePositionX()`, `VDP_GetSpritePositionY()`, `VDP_GetSpritePattern()`
  e, no modo 1, `VDP_GetSpriteColorSM1()` leem o atributo da VRAM. Uma cópia em
  RAM é mais rápida.
* `VDP_DisableSpritesFrom(n)` encerra a lista em `n`; `VDP_HideSprite(n)` esconde
  só um.
* O VDP mostra o sprite uma linha abaixo do seu Y.
* Os sprites além do limite da linha somem. Os de número menor têm prioridade.
  Alternar a ordem a cada quadro os faz piscar em vez de sumir.
* Mais cores se obtêm com camadas sobrepostas. No modo 2, a opção CC
  (`VDP_SPRITE_CC`) combina as cores de sprites sobrepostos.

### Tabela sombra: todos os sprites de uma vez

Atualizar sprite por sprite demora e pode aparecer pela metade. Prepare a tabela
inteira em RAM e envie-a num bloco logo após o V-blank:

```c
VDP_Sprite g_SAT[32];                   // Y, X, Pattern, Color

// durante o quadro
g_SAT[0].X = x;
g_SAT[0].Y = y;
g_SAT[count].Y = VDP_SPRITE_DISABLE_SM1;

// logo após o V-blank
VDP_WriteVRAM((const u8*)g_SAT, g_SpriteAttributeLow, g_SpriteAttributeHigh,
	(count + 1) * sizeof(VDP_Sprite));
```

A tabela completa tem 128 bytes. No modo 2 as cores ficam noutra tabela, de 16
bytes por sprite: defina antes do laço as que não mudam. `Pawn_PrepareDraw()` e
`Pawn_CommitDraw()` aplicam esse método a um personagem.

### Efeitos em sprites

`sprite_fx` espelha, gira, corta e mascara formas em RAM:
`SpriteFX_FlipHorizontal16(src, dest)` e similares. Calcular as formas espelhadas
na carga economiza ROM; fazê-lo durante o jogo custa tempo.

## Cores e paleta

`VDP_SetColor(c)` define a borda. As 16 cores do MSX1 são `COLOR_BLACK`,
`COLOR_WHITE`, `COLOR_LIGHT_RED`... A cor 0 é transparente. No MSX2 há 16
entradas de 512 cores, com 3 bits por componente:

```c
VDP_SetPaletteEntry(1, RGB16(7, 3, 3));
VDP_SetPalette(g_Palette);              // 2 bytes por entrada
```

Um fade é a mesma paleta com os componentes reduzidos um passo a cada poucos
quadros. `RGB8(r, g, b)` monta uma cor da SCREEN 8.

## Scroll

O módulo `scroll` move uma janela sobre um mapa maior que a tela, nos modos de
tiles. As opções `SCROLL_SRC_*` dão o tamanho do mapa e `SCROLL_DST_*`, a janela.
No MSX2 o movimento horizontal é por pixel, com o registrador R#18 mudado entre
duas interrupções de linha e sprites mascarando as bordas. O vertical é por tile.
No MSX1 os dois são por tile.

```c
u8 firstFree = Scroll_Initialize((u16)g_Map);   // os primeiros sprites são as máscaras

// a cada quadro, em RAM
Scroll_SetOffsetH(speed);
g_SAT[firstFree].X = playerX + (g_Scroll_OffsetX & 7);  // compensa o ajuste fino
Scroll_PrepareSAT(g_SAT);

// depois do V-blank
WaitVBlank();
Scroll_UpdateWithSAT(g_SAT, firstFree + 2);     // os sprites, depois o layout
```

* Compense só o X. O ajuste fino não é aplicado na vertical.
* `Scroll_Update()` sozinha faz tudo depois do V-blank, para um programa sem
  tabela sombra.
* O movimento fino precisa de um hook em `H_KEYI` que chame
  `Scroll_HBlankAdjust()`. Copie o do `s_scroll`: ele salva todos os
  registradores e restaura a seleção do registrador de status.
* O layout é escrito à frente do feixe: cerca de 2,5 linhas por fileira de
  tiles, contra 8 da exibição. Comece no V-blank.

Alternativas: `VDP_SetVerticalOffset()` rola na vertical por hardware no MSX2;
`VDP_SetHorizontalOffset()`, na horizontal no MSX2+.

## Modos bitmap: comandos do VDP

No MSX2 o VDP copia e preenche retângulos enquanto a CPU segue trabalhando:

| Função | Operação |
|---|---|
| `VDP_CommandHMMV(dx, dy, nx, ny, color)` | preenchimento rápido |
| `VDP_CommandHMMM(sx, sy, dx, dy, nx, ny)` | cópia rápida na VRAM, sem transparência |
| `VDP_CommandLMMM(..., op)` | cópia na VRAM com operação; `VDP_OP_TIMP` pula a cor 0 |
| `VDP_CommandHMMC(addr, dx, dy, nx, ny)` | cópia rápida da RAM |
| `VDP_CommandLMMC(addr, ..., op)` | cópia da RAM com operação, um byte por pixel |
| `VDP_CommandLINE(...)`, `PSET`, `POINT`, `SRCH` | linhas, pontos, busca |
| `VDP_CommandWait()` | espera o fim do comando atual |

Os comandos rápidos trabalham com bytes inteiros: em SCREEN 5 e 7, X e largura
pares. Em SCREEN 6, múltiplos de 4. Um comando novo espera o anterior. `draw`
acrescenta linhas, caixas e círculos.

### Duas páginas

Apagar e redesenhar na página visível cintila. Desenhe na página oculta e
troque:

```c
void Frame(u16 x, u16 y)
{
	u16 top = g_DrawPage ? 256 : 0;				// 256 linhas por página na SCREEN 5

	VDP_CommandHMMV(0, top, 256, 212, 0x11);	// limpa a página oculta
	VDP_CommandLMMM(0, 512, x, top + y, 16, 16, VDP_OP_TIMP);
	VDP_CommandWait();							// o último comando precisa terminar

	WaitVBlank();
	VDP_SetPage(g_DrawPage);					// mostra a página
	g_DrawPage ^= 1;
}
```

Limpar uma página inteira leva vários quadros. Um jogo guarda o fundo sob cada
objeto e restaura só isso; cada página precisa da sua cópia, porque as duas
mostram momentos diferentes. O `s_swsprt` faz assim. SCREEN 5 e 6 têm quatro
páginas com 128 KB de VRAM; SCREEN 7 e 8 têm duas.

Para tiles num modo bitmap, `tile` mantém um conjunto numa página da VRAM e o
copia com comandos do VDP: `s_swtile`.

## Texto

```c
Print_SetTextFont(g_Font_MGL_Sample8, 1);     // modos de tiles: carregada como padrões a partir do 1
Print_SetBitmapFont(g_Font_MGL_Sample6);      // modos bitmap
Print_SetColor(COLOR_WHITE, COLOR_BLACK);
Print_DrawTextAt(10, 5, "SCORE");
Print_DrawIntAt(16, 5, g_Score);
Print_DrawFormat("%i x %4x %s", 12, 0x1234, "ok");
```

As posições são em caracteres nos modos de tiles e em pixels nos bitmap.
`Print_DrawFormat()` aceita `%i %d %u %x %c %s` para 16 bits, e `%I %D %U %X`
para 32. É lenta: no jogo, redesenhe um número só quando ele mudar. Sombra e
contorno existem nos modos bitmap.

Com `PRINT_USE_FRAME=TRUE`, uma janela mantém o texto numa área da tela:

```c
Print_DrawBox(4, 10, 24, 11);
Print_SetFrame(5, 11, 22, 9);   // X, Y, largura, altura
Print_DrawText(g_Story);
Print_DisableFrame();
```

As posições passam a ser relativas à janela, as linhas quebram na borda direita, e
o que não cabe abaixo não é desenhado. `Print_ClearFrame()` limpa só a janela. Com
`PRINT_USE_DRAW_STYLE=TRUE`, `Print_SetDrawStyle()` escolhe linhas e caixas
simples, duplas, tracejadas ou cheias. A fonte precisa ter esses caracteres, como
`font_mgl_sample6.h` e `font_mgl_sample8.h`. Exemplo: `s_text`.
Essas opções mudam o engine: veja [opções do engine](build-system.md#opções-do-engine).

As fontes estão em `engine/content/font/`. A fonte e os seus tiles dividem os 256
padrões: escolha o primeiro padrão da fonte de acordo.

## V9990

`v9990` controla a placa Graphics 9000: modos de tiles P1 e P2, modos bitmap,
scroll, sprites, paleta e comandos. Veja o `s_v9990`.
