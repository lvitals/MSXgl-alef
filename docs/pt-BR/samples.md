# Samples

*[English](../en/samples.md)* · [Índice](README.md)

Cada sample é `projects/samples/s_<nome>.c`, com as variáveis do Makefile em
`s_<nome>.mk`. A saída é `build/<sample>/<sample>`, com a extensão do formato.

```sh
make                                  # na raiz, uma vez: o SDK
cd projects/samples
make s_game                           # um
make                                  # todos
make SAMPLE=s_game TARGET=DOS1 BUILD=build/s_game_DOS1 all    # outro formato
make content                          # refaz as imagens a partir de datasrc/
```

Bons pontos de partida:

| Para aprender | Veja |
|---|---|
| o mínimo | `s_hello` |
| a estrutura de um jogo | `s_game` |
| scroll e sincronização | `s_scroll` |
| duas páginas nos modos bitmap | `s_swsprt` |
| ROMs grandes | `s_mapper`, `s_arkos` |
| música e efeitos | `s_ayfx`, `s_arkos`, `s_aky`, `s_trilo` |
| menus, textos, gravação | `s_menu`, `s_loc`, `s_save` |

| Sample | O que mostra | Máquina | Formato |
|---|---|---|---|
| `s_aky` | players Arkos AKY (3, 6, 9 e 12 canais) com efeitos sonoros | MSX1 | `ROM_ASCII8` |
| `s_arkos` | players do Arkos Tracker II (AKG, AKM, AKY, AKY 6 canais, Darky) | MSX1 | `ROM_ASCII8` |
| `s_ayfx` | efeitos sonoros ayFX sobre música PT3 | MSX2 | `ROM_32K` |
| `s_bios` | chamadas da BIOS | MSX1 | `ROM_32K` |
| `s_cine` | cinemática: texto, sprite, música, fade e um vídeo em segmentos (`mgc`) | MSX2 | `ROM_ASCII8` |
| `s_clock` | relógio de tempo real (RTC) | MSX2 | `ROM_32K` |
| `s_crypt` | codificação e decodificação de dados | MSX1 | `ROM_32K` |
| `s_dos` | programa MSX-DOS (arquivos no disco) | MSX2+ | `DOS1` |
| `s_dos0` | programa que dá boot do disco, sem MSX-DOS | MSX2 | `DOS0` |
| `s_dos2` | funções do MSX-DOS 2 | MSX2 | `DOS2` |
| `s_dosmap` | mapper de ROM emulado no mapper de memória do MSX-DOS 2 | MSX1 | `DOS2_MAPPER` |
| `s_draw` | funções de desenho (linhas, caixas, círculos) | MSX2 | `ROM_32K` |
| `s_drv` | driver em binário cru | MSX1 | `RAW` |
| `s_game` | módulo de jogo: estados, laço principal, personagem com física | MSX1 | `ROM_32K` |
| `s_gm3` | scroll em várias direções no Graphic 3 (SCREEN 4) | MSX2 | `ROM_32K` |
| `s_hello` | "Hello world" no modo texto (SCREEN 0) | MSX1 | `ROM_32K` |
| `s_jmega` | joypad Mega Drive (JoyMega) | MSX1 | `ROM_32K` |
| `s_joystk` | joystick | MSX1 | `ROM_32K` |
| `s_keybrd` | teclado | MSX1 | `ROM_32K` |
| `s_image` | PNG convertido pelo `msximg` para SCREEN 2, 3, 5 e 12, comprimido em ZX0 e em segmentos | MSX2+ | `ROM_ASCII16` |
| `s_lgun` | pistolas de luz, com a calibração da Phenix (K) | MSX2 | `ROM_48K_ISR` |
| `s_loc` | localização (textos em vários idiomas) | MSX1 | `ROM_32K` |
| `s_lpt` | impressora | MSX1 | `ROM_32K` |
| `s_lvgm` | player de VGM leve (lVGM) no MSX-DOS 2 | MSX1 | `DOS2` |
| `s_mapper` | ROM com mapper ASCII8: segmentos e chamada a outro banco | MSX1 | `ROM_ASCII8` |
| `s_math` | funções matemáticas (aleatório, curvas) | MSX2 | `ROM_32K` |
| `s_menu` | módulo de menu | MSX1 | `ROM_32K` |
| `s_mouse` | mouse | MSX1 | `ROM_32K` |
| `s_ndp` | player NDP | MSX1 | `ROM_32K` |
| `s_neomap` | mapper NEO-8 (segmentos acima de 256) | MSX1 | `ROM_NEO8` |
| `s_ntap` | Ninja Tap (vários joysticks) | MSX1 | `ROM_32K` |
| `s_onet` | placa de rede ObsoNET | MSX1 | `ROM_16K_P2` |
| `s_pac` | SRAM do cartucho PAC | MSX1 | `ROM_32K` |
| `s_paddle` | paddle | MSX1 | `ROM_48K_ISR` |
| `s_pcmenc` | PCM-Encoder (PCM no PSG) | MSX1 | `ROM_32K` |
| `s_pcmplay` | player de PCM | MSX1 | `ROM_32K` |
| `s_print` | impressão de texto (fontes, modos, efeitos) | MSX2 | `ROM_32K` |
| `s_psg` | controle do PSG e notas | MSX1 | `ROM_32K` |
| `s_pt3` | player PT3 (Vortex Tracker) | MSX2 | `ROM_32K` |
| `s_qrcode` | gerador de QR code | MSX2 | `ROM_32K` |
| `s_qrtiny` | gerador de QR code, versão pequena | MSX2 | `ROM_32K` |
| `s_save` | gravação de dados (disco, PAC) | MSX1 | `ROM_32K` |
| `s_scroll` | scroll com sprites e tabela sombra | MSX2 | `ROM_32K` |
| `s_sm1` | sprites modo 1 (MSX1) | MSX1 | `ROM_32K` |
| `s_sprite` | sprites modo 2 (MSX2) | MSX2 | `ROM_32K` |
| `s_sprtfx` | efeitos em sprites (rotação, espelho, corte, máscara) | MSX2 | `ROM_32K` |
| `s_swsprt` | sprites por software com duas páginas | MSX2 | `ROM_ASCII8` |
| `s_swtile` | tiles por software | MSX2 | `ROM_32K` |
| `s_sys` | módulo de sistema (slots, informação da máquina) | MSX1 | `ROM_32K` |
| `s_text` | modos de texto, janela de texto e estilos de caixa | MSX2 | `ROM_32K` |
| `s_trilo` | player do Trilo Tracker (SCC) | MSX1 | `ROM_KONAMI_SCC` |
| `s_usr` | rotina USR do BASIC (Ninja Tap) | MSX1 | `BIN_USR` |
| `s_v9990` | VDP V9990 (Graphics 9000) | MSX1 | `ROM_32K` |
| `s_vdpcmd` | comandos do VDP (MSX2) | MSX2 | `ROM_32K` |
| `s_vgm` | player de VGM (PSG, SCC, MSX-Music, MSX-Audio) | MSX1 | `ROM_ASCII16` |
| `s_vgmfm` | player de VGM com os cartuchos Moonsound e Makoto | MSX1 | `ROM_ASCII16` |
| `s_video` | vídeo feito pelo `msximg`, com dois buffers (`mgv`) | MSX2 | `ROM_ASCII16` |
| `s_wavegm` | WaveGame (MSX Pico) | MSX1 | `ROM_32K` |
| `s_wyz` | player WYZ | MSX1 | `ROM_32K` |
| `s_wyz2` | player WYZ 2 | MSX1 | `ROM_32K` |
| `s_zip` | descompressão de dados (Bitbuster, Bitbuster 2, LZ48, Pletter, ZX0, RLEp, RLE0, RLE4, RLE8), para a RAM (espaço) ou para a VRAM (return) | MSX2 | `DOS1` |

O `s_game` também é montado em `BIN_DISK`, `BIN_TAPE`, `DOS0`, `DOS1` e `DOS2`,
em `build/s_game_<formato>/`. As opções de mapper do emulador estão em
[Primeiros passos](getting-started.md#executar).

## Outros projetos

| Projeto | Conteúdo |
|---|---|
| `projects/template` | ponto de partida para MSX1 |
| `projects/template_msx2` | o mesmo para MSX2 |
| `projects/targets` | um programa em cada formato e tamanho de mapper, com opções de boot e interrupção |
| `projects/tests/video_frequency` | diagnóstico do `VIDEO_FREQ` |
| `projects/tests/regression` | testes automáticos do engine, com OK ou FAIL na tela; duas variantes de opções |
| `projects/tests/features` | o mesmo para os recursos acrescentados depois da MSXgl 1.5.3 |
| `projects/tests/compress` | os descompressores, para RAM e VRAM, com os limites de 16 e 64 KB; dezoito variantes: formatos, dados do `msxzip` ou dos compressores originais, e MSX1 ou MSX2 |
| `projects/tests/mapper` | mappers de 16 bits: segmentos acima de 255 e `set_bank` |
| `projects/tests/sound` | vários PSGs, chips de som, players VGM e lVGM; seis variantes de opções. Os testes de um chip ausente mostram SKIP |
| `projects/tests/device` | pistolas de luz, com os sinais e uma tela lenta simulados; endereços do V9990, com uma GFX9000 |
| `projects/tests/library` | uma biblioteca do usuário (`TARGET = LIB`) e um programa que a liga |
| `projects/tests/movie` | os players de vídeo e de cinemáticas, com os quadros, os segmentos e a música simulados; duas variantes: um e dois buffers |
| `projects/tests/jsx` | controles JSX e JSX-C, simulados pelo script `jsx.tcl` do openMSX; sem ele os testes mostram SKIP |
| `projects/tests/dos` | `File_Copy` com MSX-DOS 2, inclusive os erros: sem origem, sem destino e disco cheio |
