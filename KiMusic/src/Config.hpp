// =============================================================================
//  Config.hpp  -  Pinagem e constantes do KiMusic (layout Walkman)
// -----------------------------------------------------------------------------
//  Pinagem completa e ligacoes: Documentação/Pinagem.md
//  Os pinos do display (TFT_*) ficam no platformio.ini (build_flags), porque
//  a biblioteca TFT_eSPI le de la.
//  Itens [DECISAO] ainda nao foram decididos: trocar e so mudar a linha aqui.
// =============================================================================
#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <stdint.h>

namespace Config
{
    // ---- Controles (funcao -> pino). Todos ligados ao GND, com pull-up interno. ----
    // Ordem fisica na borda de cima (carcaca v2.1, como a HiBy M500), da esquerda:
    // FN, Proxima, Play, Anterior, Energia, coroa.
    constexpr uint8_t PIN_WHEEL_A     = 6;    // coroa (encoder EC11) A / CLK
    constexpr uint8_t PIN_WHEEL_B     = 7;    // coroa B / DT
    constexpr uint8_t PIN_WHEEL_CLICK = 16;   // clique da coroa
    constexpr uint8_t PIN_POWER       = 5;    // Energia: tecla de apertar (chave tactil 6x6); tem que ser o 5: acorda do deep sleep
    constexpr uint8_t PIN_PREVIOUS    = 18;
    constexpr uint8_t PIN_PLAY        = 17;
    constexpr uint8_t PIN_NEXT        = 8;
    constexpr uint8_t PIN_FN          = 4;    // FN: deslizante com trava (LOW = controles travados)
    constexpr uint8_t PIN_UI_TOGGLE   = 0;    // botao BOOT da DevKitC: troca a fita A <-> B (depuracao)
    // Opcional: CHRG do TP4056 (dreno aberto, LOW = carregando; pull-up interno). Sem o fio: HIGH, sem raio.
    constexpr uint8_t PIN_CHARGING    = 48;

    // ---- I2C: medidor de bateria (MAX17048, 0x36) ----
    constexpr uint8_t PIN_I2C_SDA     = 47;
    constexpr uint8_t PIN_I2C_SCL     = 2;
    constexpr uint32_t I2C_HZ         = 400000;

    // ---- Energia ----
    constexpr uint8_t PIN_MODULES_POWER = 1;  // chave de tela/SD/DAC/amp (Documentação/Pinagem.md, secao 6)
    // Nivel do GPIO 1 que liga os modulos: LOW = AO3401 direto no gate (tela em 3,3 V);
    // HIGH = AO3401 na bateria comandado por um AO3400 (tela na bateria).
    constexpr uint8_t MODULES_POWER_ON = 0;   // 0 = LOW, 1 = HIGH (Config.hpp nao inclui o Arduino.h)

    // ---- Outros ----
    constexpr uint8_t PIN_SD_CS     = 15;   // SD divide o SPI com o display
    constexpr uint32_t SD_SPI_HZ    = 20000000;   // padrao da biblioteca e 4 MHz; SD em SPI aceita ate 25 MHz
                                                  // (se der erro de leitura com fios longos, baixe para 10 MHz)
    constexpr uint8_t PIN_BACKLIGHT = 21;   // LED do display (PWM = brilho)
    constexpr uint8_t SCREEN_ROTATION = 1;  // paisagem; 3 = girada 180 graus (conector do outro lado)

    // ---- DAC PCM5102A (I2S) ----
    constexpr uint8_t PIN_I2S_BCK   = 40;   // BCK
    constexpr uint8_t PIN_I2S_LRCK  = 41;   // LCK / LRCK
    constexpr uint8_t PIN_I2S_DOUT  = 42;   // DIN
    constexpr uint8_t PIN_DAC_MUTE  = 39;   // XSMT do DAC + SHDN do MAX97220: HIGH = som, LOW = mudo
    constexpr uint32_t AUDIO_RING_KB = 128;  // anel de leitura do SD na PSRAM (64..256); sem PSRAM e 16

    // ---- Tempos dos botoes ----
    constexpr uint32_t WHEEL_HOLD_MS    = 1000;   // segurar o clique da roda
    constexpr uint32_t SEEK_HOLD_MS     = 500;    // segurar Anterior/Proxima comeca a avancar
    constexpr uint32_t SEEK_REPEAT_MS   = 300;    // e avanca de novo a cada
    constexpr uint32_t POWER_HOLD_MS    = 2000;   // segurar a Energia: liga (desligado) / desliga (ligado)

    // ---- Economia de energia ----
    constexpr uint32_t SCREEN_DIM_MS      = 10000;   // sem mexer: escurece (0 = nunca)
    constexpr uint32_t SCREEN_OFF_MS      = 30000;   // sem mexer: apaga a tela, a musica continua (0 = nunca)
    constexpr int SCREEN_DIM_PERCENT      = 10;      // brilho escurecido
#ifdef KIMUSIC_TELA_35
    constexpr int SCREEN_BRIGHTNESS_DEFAULT = 60;    // 3,5": luz de fundo de ~95 mA no maximo
#else
    constexpr int SCREEN_BRIGHTNESS_DEFAULT = 80;
#endif
    constexpr uint32_t SCREEN_OFF_CPU_MHZ = 80;      // tela apagada; se o log mostrar underrun, use 160
    constexpr uint32_t CPU_MHZ            = 240;
    constexpr uint32_t RESUME_SAVE_MS     = 30000;   // tocando: grava musica e posicao (NVS) a cada

    // ---- Bateria ----
    constexpr uint32_t BATTERY_PERIOD_MS = 30000;   // le o MAX17048 a cada 30 s
    constexpr int BATTERY_SHUTDOWN_PERCENT = 5;     // abaixo disso: avisa e desliga salvando
    constexpr int BATTERY_LOW_PERCENT = 15;         // ate aqui: icone vermelho piscando e aviso ao acender

    // ---- Diversos ----
    constexpr uint32_t SERIAL_BAUD  = 115200;
    constexpr uint32_t HEALTH_LOG_MS = 600000;    // heap, PSRAM, underruns, carga e SPI no log (teste longo)
    // Nivel do log: CORE_DEBUG_LEVEL no platformio.ini
    constexpr uint8_t BACKLIGHT_LEDC_CHANNEL = 7;  // canal PWM (LEDC) da luz de fundo

    // ---- Cartao SD ----
    constexpr const char *MUSIC_FOLDER    = "/music";      // MP3 tocados (com subpastas)
    constexpr const char *COVER_FOLDER    = "/cover";      // capas: /cover/<nome da musica>.jpg|.jpeg|.png
    constexpr const char *PLAYLIST_FOLDER = "/playlists";  // playlists: /playlists/<nome>.m3u
    constexpr const char *FAVORITES_NAME  = "Favoritas";   // playlist do "Favoritar musica"
}

// Tela de musica (fita cassete): 1 = A (fita na tela toda), 2 = B (fita em cima + faixa de
// informacoes embaixo). Mude aqui ou com -D KIMUSIC_UI_VARIANT=2 no platformio.ini.
#ifndef KIMUSIC_UI_VARIANT
#define KIMUSIC_UI_VARIANT 1
#endif

#endif
