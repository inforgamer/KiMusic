# KiMusic — trocar a tela 2,8" ILI9341 (320x240) pela 3,5" ST7796 (480x320)

Branch: `feature/tela-3.5-st7796`. Não mexa no áudio. Mantenha o build da tela antiga funcionando por flag.

Módulo novo: LCDwiki MSP3525 (3,5" IPS, ST7796U, SPI 4 fios, 480x320, sem toque). Pinagem igual à da 2,8":
VCC, GND, LCD_CS, LCD_RST, LCD_RS (DC), SDI (MOSI), SCK, LED (luz de fundo), SDO (MISO), SD_CS.

## Tarefas
1. **Flag de tela** em `Config.hpp`/`platformio.ini`: `KIMUSIC_TELA_35` (ST7796 480x320) e o padrão antigo (ILI9341 320x240).
   O env do Wokwi continua com ILI9341, porque o Wokwi não simula o ST7796.
2. **TFT_eSPI** (build_flags do env novo):
   - `-DST7796_DRIVER`, `-DTFT_WIDTH=320`, `-DTFT_HEIGHT=480` (em retrato; a rotação deita).
   - Mesmos pinos CS/DC/RST/MOSI/SCK/MISO/BL de hoje.
   - `SPI_FREQUENCY` 40 MHz (testar 60/80 depois); `SPI_READ_FREQUENCY` 16 MHz.
   - Se as cores saírem invertidas ou com vermelho/azul trocados: `-DTFT_INVERSION_ON`/`OFF` e `-DTFT_RGB_ORDER=TFT_BGR`.
3. **Rotação**: `setRotation(1)` ou `(3)` para paisagem com o conector à esquerda (conferir na placa).
4. **LVGL 8.3**:
   - `hor_res = 480`, `ver_res = 320` (tirar de constantes, nada fixo em 320/240).
   - Buffers de desenho em RAM interna com DMA: 2 × (480 × 40 linhas × 2 bytes) ≈ 76 KB; se faltar RAM, 30 linhas.
   - O flush continua igual (troca de bytes, `pushColors`/DMA), só muda o tamanho.
5. **Interface**: procurar todo número fixo de posição e tamanho (320, 240, 160, 120…) e trocar por
   `lv_disp_get_hor_res/ver_res` ou layout flex/grid. Aumentar as fontes um degrau
   (ex. Montserrat 14→18, 20→26) e a capa do álbum (ex. 120→180 px).
6. **Desempenho**: a tela cheia tem o dobro de pixels (480x320x2 = 307 KB por quadro, ~60 ms a 40 MHz).
   Usar só atualização parcial (LVGL já faz), evitar animações de tela cheia e confirmar que a tarefa de
   áudio não sofre: rodar 30 min com a tela mudando e contar underruns. O mutex do SPI (tela + SD) continua obrigatório.
7. **Luz de fundo**: corrente 95 mA (antes ~80 mA). Manter PWM no pino LED; baixar o brilho padrão para ~60%
   e desligar com a tela apagada.
8. **Alimentação**: a LCDwiki dá 5,0 V de trabalho para esse módulo. Conferir no módulo se o VCC aceita 3,3 V;
   se não aceitar, ligar o VCC no 5 V/bateria (a lógica continua 3,3 V). Anotar no README.
9. **Testes**: atualizar os testes de host que usam o tamanho da tela; build dos dois envs sem aviso.

## Entregar
Diff por tarefa, prints/foto da tela nova, número de underruns no teste de 30 min e o que ficou pendente.
