# Desenvolvimento do engine

*[English](../en/engine-development.md)* · [Índice](README.md)

Para quem altera o engine, escreve assembly ou porta código para ele.

## Regras

* C99 e as extensões GNU do [`alefc`](https://github.com/lvitals/alef):
  `__asm__`, `__attribute__`. Nada específico de outros compiladores para Z80.
* O build usa só Makefiles, `sh`, `alefc` e as ferramentas C de `tools/`. Sem
  scripts em outras linguagens.
* Um projeto é independente: copiado para outro lugar, monta com um SDK instalado.
* Uma correção segue o que o hardware faz, não um emulador. Confira em dois, a 50
  e 60 Hz.
* Toda saída vai para `build/`.

## Convenção de chamada

* Todo argumento fica na pilha, numa palavra de 16 bits cada. Na entrada, o
  primeiro está em `SP+2`, o segundo em `SP+4`...
* O resultado fica em `HL`; um de 8 bits é estendido a 16.
* Quem chama remove os argumentos.
* Uma função pode alterar `AF`, `BC`, `DE`, `HL` e `IY`. Precisa preservar `IX` e
  a pilha.
* Os nomes de C não têm prefixo: `main` em C é `main` em assembly.

## Assembly

Uma função inteira, com `__NAKED`: sem prólogo; ela lê os argumentos e retorna por
conta própria.

```c
// u8 Add(u8 a, u8 b)
__NAKED u8 Add(u8 a, u8 b)
{
	__asm
		ld hl,2
		add hl,sp
		ld a,(hl)		// a
		inc hl
		inc hl
		add a,(hl)		// b
		ld l,a
		ld h,0
		ret
	__endasm;
}
```

Um trecho com operandos, como no GCC:

```c
inline void Port_Out(u8 value) { __asm__ volatile("out (0x99),a" : : "a"(value)); }
```

`system_port.h` tem `Port_Write(porta, valor)` e `Port_Read(porta)`.

Os arquivos `.asm` passam pelo pré-processador C: `#include`, `#define` e `#if`
funcionam. A sintaxe é a da Zilog com diretivas GNU: `.globl`, `.db`, `.dw`,
`.ds`, `.macro`/`.endm`, `.include`, `.incbin`. Num cabeçalho incluído por um
`.asm`, esconda o C com `#if !defined(__ASSEMBLER__)`.

Variáveis em endereço fixo: `(*(volatile u8*)(0xF3E9))`.

## O VDP e as interrupções

O VDP recebe um endereço ou registrador em duas escritas na porta 0x99. Uma
interrupção entre elas que use essa porta corrompe a sequência. Proteja cada par
com `di`/`ei`, ou com as macros do `vdp.c`. Dentro de uma interrupção, não chame o
que religa as interrupções, como `VDP_CommandWait()`.

## Acrescentar um módulo

1. `engine/src/mymodule.h` e `.c`, com um `.asm` opcional de mesmo nome.
2. As opções dele, com os padrões, em `engine/config/msxgl_config.h`.
3. O nome em `MODULES` do `engine/lib.mk`. Inclua-o também em:
   * `CLASSMODULES`, se o código depende de `TARGET`;
   * `OWNMODULES`, se define funções que outro módulo tem: duas bibliotecas
     ligadas juntas não podem repetir um símbolo;
   * `SIGNMODULES`, se depende da assinatura da aplicação.
4. Um sample em `projects/samples`: `s_<nome>.c`, `s_<nome>.mk` e o nome em
   `SAMPLES`.
5. Uma linha na [referência dos módulos](module-reference.md), nos dois idiomas.

Depois, `make && make projects`: precisa terminar sem erros nem avisos.

## Acrescentar um formato de programa

Um arquivo em `engine/target/`:

| Variável | Significado |
|---|---|
| `TARGETNAME` | o `TARGET_<nome>` do `config_option.h` |
| `LIBCLASS` | classe do programa: `rom romisr bin dos0 dos1 dos2` |
| `CRT0`, `EXT` | fonte do início, extensão |
| `ORG`, `RAM`, `FILL` | endereço do código, das variáveis, tamanho do segmento ou da ROM |
| `PAGES` | primeira e última página de uma ROM simples |
| `MAPPER`, `SEGS`, `BANKS`, `ISRSEG`, `PAGE0SEG` | ROMs com mapper |
| `SIGNTEXT`, `FORCESIGN`, `HASISR`, `DOSISR`, `DISK` | assinatura, interrupção, disco |

## Portar código da MSXgl original

A API é a mesma, e a maior parte do código C compila sem mudança. O que muda:

| Original | Aqui |
|---|---|
| `msxgl_config.h` em cada projeto | `OPTIONS`, e o `config/msxgl_config.h` comum |
| `project_config.js` | as variáveis do `Makefile` |
| `__naked`, `__sdcccall`, `__z88dk_*` | `__NAKED`, argumentos na pilha |
| `__sfr __at(0x99) port` | `Port_Write()`, `Port_Read()` |
| `__at(ADDR) u8 var` | um ponteiro para o endereço fixo |
| dados postos num segmento com `__at` | fontes de segmento ou `RAWFILES` |
| `__banked` | seleciona o segmento, chama, restaura (`s_mapper`) |
| `_nome` em assembly | `nome` |
| estrutura passada onde se espera ponteiro | `&estrutura` |

As rotinas em assembly precisam ser reescritas para a convenção de chamada acima.
As estruturas não têm bytes de alinhamento.

Acréscimos deste port:

* `VDP_SetModeHidden()`;
* `Pawn_PrepareDraw()`, `Pawn_CommitDraw()`, `Pawn_LoadShapes()` e
  `Pawn_SetColorShade()`;
* `Scroll_Prepare()`, `Scroll_PrepareSAT()` e `Scroll_UpdateWithSAT()`;
* `VIDEO_FREQ`;
* `Game_WaitVSync()` sempre espera um quadro novo.

Não disponíveis: um target que gere biblioteca do usuário (`LIB`), e as opções do
script de build original que só dizem respeito ao compilador ou aos emuladores
dele.
