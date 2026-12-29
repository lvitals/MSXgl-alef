# Desempenho e depuração

*[English](../en/performance-and-debugging.md)* · [Índice](README.md)

## O orçamento do quadro

O Z80 trabalha a 3,58 MHz; uma linha de varredura dura 228 ciclos.

| | 60 Hz | 50 Hz |
|---|---|---|
| linhas por quadro | 262 | 313 |
| ciclos por quadro | 59.736 | 71.364 |
| V-blank, tela de 192 linhas | 70 linhas, cerca de 16.000 ciclos | 121 linhas, cerca de 27.600 |
| V-blank, tela de 212 linhas | 50 linhas, cerca de 11.400 ciclos | 101 linhas, cerca de 23.000 |

Uma instrução do Z80 leva de 5 a 24 ciclos no MSX. Um quadro de 60 Hz são, então,
umas 6.000 instruções, para tudo.

Exemplos medidos nos samples:

| Trabalho | Custo |
|---|---|
| animação, movimento e colisão de um pawn | cerca de 100 linhas |
| envio de uma tabela de sprites pronta | 6 a 8 linhas |
| layout de uma janela 32×20, enviado da RAM | cerca de 2,5 linhas por fileira |

Daí a ordem usada pelos samples: primeiro enviar, depois calcular.

## Medir

**Com a cor da borda**, em qualquer máquina ou emulador:

```c
VDP_SetColor(COLOR_LIGHT_RED);
UpdateEnemies();
VDP_SetColor(COLOR_BLACK);
```

A altura da faixa vermelha é o custo, em linhas.

**Contar quadros perdidos**: compare o contador da interrupção no início de duas
iterações. Uma diferença acima de 1 é um quadro perdido.

**Com o emulador**: o openMSX e outros mostram os ciclos e a VRAM. As macros de
perfil do `debug.h` (`PROFILE_TOOL`) alimentam scripts do openMSX.

Uma imagem correta no fim do quadro pode ter sido escrita na hora errada. Para
achar uma cintilação, observe a linha em que cada escrita acontece, não só a VRAM.

## Acelerar

1. **Faça menos por quadro.** Atualize inimigos distantes a cada dois quadros;
   redesenhe o placar só quando mudar; divida o trabalho longo entre quadros.
2. **Envie em blocos.** Uma `VDP_WriteVRAM()` de 128 bytes custa muito menos que
   32 chamadas.
3. **Calcule antes**, em tabelas: trajetórias, multiplicações, endereços de linha.
4. **Use `u8`.** Operações de 16 bits custam no mínimo o dobro; as de 32, muito
   mais. Evite `*`, `/` e `%` por algo que não seja potência de dois.
5. **Evite a multiplicação escondida num índice.** Estruturas de 8, 16 ou 32
   bytes, ou um ponteiro que avança.
6. **Variáveis globais ou `static`** costumam ser mais rápidas que muitas locais.
7. **Poucos parâmetros**: cada um passa pela pilha.
8. `OPTIM = SPEED` para o código que roda a cada quadro.
9. **Assembly por último**, no laço que a medição apontar.

## Depurar com o gdb

```sh
make clean
make DEBUG=1 debug
```

O fMSX (uma versão com `-debugger`) inicia com o gdb conectado:

```
break mygame.c:42
continue
next, step, finish, bt
print g_Player
print (u8)g_Sum
x/32xb 0xC000
info registers
```

`DEBUG=1` grava o `build/NAME.elf` com símbolos e linhas; o programa em si é o
mesmo. As bibliotecas instaladas não têm informação de linha; o depurador mostra o
assembly delas.

## Rastros sem depurador

* **Na tela**: `Print_DrawFormat()` numa linha reservada.
* **Na impressora**: `device/printer` envia texto a uma impressora emulada, que
  muitos emuladores gravam num arquivo. A tela não é tocada.
* **`debug.h`**: `DEBUG_LOG`, `DEBUG_PRINT`, `DEBUG_ASSERT`, `DEBUG_BREAK` para
  Emulicious e openMSX, escolhidos por `DEBUG_TOOL`, com o módulo `debug` montado
  por `LIBSRC`. No padrão não geram código.
* **O mapa**: `build/NAME.map` dá o endereço de cada símbolo, para visualizadores
  de memória e breakpoints de qualquer emulador.

## Testes automáticos

Com um fMSX que tenha estas opções, uma ROM pode ser conferida sem janela:

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
fmsx -nosync -frames 600 -keys ... -dumpscreen ... build/mygame.rom
```

Torne o programa determinístico: semente aleatória fixa, teclas roteirizadas.
`projects/tests/video_frequency` é um exemplo: mostra a política de frequência, a
frequência efetiva, o registrador e os contadores. `make matrix` o monta para cada
política e máquina.

## Solução de problemas

### Build

| Sintoma | Causa |
|---|---|
| `target/ROM_32K.mk`: arquivo não encontrado | o SDK não está instalado ou `MSXGL` está errado; rode `make` na raiz |
| `msxtool: not found` | `MSXBIN` errado, ou sem a `/` final |
| símbolo indefinido do engine | falta o módulo em `MODULES`, ou está desligada a opção que habilita a função |
| não cabe | veja [Sistema de build](build-system.md#quando-o-programa-não-cabe) |
| uma mudança não tem efeito | cabeçalhos e segmentos não são acompanhados; `make clean` |
| `VDP_INIT_50HZ ... is obsolete` | use `VIDEO_FREQ` |

### Execução

| Sintoma | Causa provável |
|---|---|
| ROM com mapper trava no boot | o emulador adivinhou outro mapper; selecione-o |
| trava quando o programa cresce | o banco trocado contém código do programa: defina `MAINSEGS`; ou as variáveis chegaram à pilha |
| trava só com drive de disco | menos RAM livre ([RAM](architecture.md#ram)) |
| trava no `Halt()` ou na espera do V-blank | interrupções desligadas, ou falta `VDP_EnableVBlank(TRUE)` |
| a espera não termina, embora a interrupção rode | a variável não é `volatile` |
| sprites cintilam ou aparecem cortados | a tabela é escrita durante a exibição: publique primeiro |
| sprites somem numa linha | mais de 4 (modo 1) ou 8 (modo 2) por linha |
| tiles ou cores aleatórios na tela | uma interrupção entre dois acessos ao VDP |
| lixo ao trocar de modo | use `VDP_SetModeHidden()` |
| sem som | falta `PSG_Apply()` ou a atualização do player |
| música mais rápida em 60 Hz | veja [50 e 60 Hz](audio.md#50-e-60-hz) |
| movimento irregular só no emulador | 50 Hz num monitor de 60 Hz repete quadros; compare com uma máquina de 60 Hz |
| `VIDEO_FREQ` sem efeito | MSX1, ou um emulador que ignora o registrador 9 |
| o pawn atravessa o chão (MSX2) | falta `Pawn_SetTileMap()` |

Teste em dois emuladores. A interrupção de linha deles difere: o fMSX a gera duas
linhas depois do valor de R#19; o openMSX, na própria linha. Código que depende de
uma linha exata só funciona num deles.
