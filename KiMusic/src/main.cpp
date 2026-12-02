// =============================================================================
//  KiMusic  -  MP3 player bare-metal (ESP32-S3 + ILI9341 + LVGL + PCM5102A)
// -----------------------------------------------------------------------------
//  Ponto de entrada: so cria os modulos, liga uns aos outros e roda o loop.
//
//    input/    Encoder, Button                       (hardware de entrada)
//    core/     Player, Menu, InputRouter + interfaces            (regras, sem Arduino, testadas no PC)
//    storage/  TrackList, SdCatalog, DemoSource      (musicas e playlists do SD)
//    system/   AudioEngine, Device, Power,           (som, brilho, ajustes, ligar/desligar,
//              FuelGauge                             bateria no I2C)
//    view/     Screen (LVGL), ScreenView             (o que aparece no display)
//    App       le a coroa e os botoes e entrega ao InputRouter
//    lib/media Mp3Info, CoverDecoder                 (leitura de MP3 e capas, testadas no PC)
//
//  Fluxo: botoes -> App -> InputRouter -> Player/Menu -> PlayerView (ScreenView) -> Screen
//                               Player -> AudioBackend (AudioEngine) -> DAC
// =============================================================================
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <esp_random.h>

#include "Config.hpp"
#include "App.hpp"
#include "core/Player.hpp"
#include "core/Menu.hpp"
#include "core/InputRouter.hpp"
#include "storage/SdCatalog.hpp"
#include "storage/DemoSource.hpp"
#include "system/AudioEngine.hpp"
#include "system/BusStats.hpp"
#include "system/Device.hpp"
#include "system/Power.hpp"
#include "view/Screen.hpp"
#include "view/ScreenView.hpp"

// ---- Modulos (objetos globais: sem alocacao dinamica) ----
Screen screen;
ScreenView view(screen);
SdCatalog catalog(SD, Config::MUSIC_FOLDER, Config::COVER_FOLDER,
                  Config::PLAYLIST_FOLDER, Config::FAVORITES_NAME);
DemoSource demo;
AudioEngine audio(SD, Config::PIN_I2S_BCK, Config::PIN_I2S_LRCK,
                  Config::PIN_I2S_DOUT, Config::PIN_DAC_MUTE);
Player player(view);
Device device(screen, player, audio, Config::PIN_POWER, Config::PIN_PREVIOUS);
Menu menu(player, view, &catalog, &device);
InputRouter router(player, menu, device, view);
App app(player, router);
Button uiButton(Config::PIN_UI_TOGGLE);   // BOOT: troca a fita A <-> B

// Inicia o cartao SD e procura as musicas e playlists.
// Retorna true se houver pelo menos um MP3 na pasta de musicas.
static bool initSD()
{
    // A tela e o SD dividem o barramento SPI. O TFT_eSPI ja chamou SPI.begin()
    // com os pinos do platformio.ini, entao basta manter a tela desselecionada.
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);

    if (!SD.begin(Config::PIN_SD_CS, SPI, Config::SD_SPI_HZ)) {
        log_e("Erro ao iniciar o SD! Usando musica demo.");
        return false;
    }
    log_i("SD iniciado: %llu bytes", SD.cardSize());

    size_t found = catalog.scan();
    log_i("Musicas em %s: %u | playlists: %u", Config::MUSIC_FOLDER,
                  (unsigned)found, (unsigned)catalog.playlistCount());
    return found > 0;
}

// Lista que o player toca: as musicas do SD ou, sem elas, a demo.
static const TrackSource &library(bool hasMusic)
{
    return hasMusic ? static_cast<const TrackSource &>(catalog.allTracks())
                    : static_cast<const TrackSource &>(demo);
}

void setup()
{
    // Acordou pela chave de energia? So liga se ela ficar 2 s apertada.
    Power::handleWakeup(Config::PIN_POWER, Config::POWER_HOLD_MS);
    // DAC e amplificador mudos antes de receberem energia (sem estalo). O pino veio
    // preso em LOW do deep sleep (Device::powerOff); solta depois de ja estar em LOW.
    pinMode(Config::PIN_DAC_MUTE, OUTPUT);
    digitalWrite(Config::PIN_DAC_MUTE, LOW);
    gpio_hold_dis((gpio_num_t)Config::PIN_DAC_MUTE);
    Power::modulesOn(Config::PIN_MODULES_POWER);

    Serial.begin(Config::SERIAL_BAUD);
    delay(500);
    log_i("KiMusic iniciando...");

    Wire.begin(Config::PIN_I2C_SDA, Config::PIN_I2C_SCL, Config::I2C_HZ);   // medidor de bateria
    screen.init();
    screen.initBacklight(Config::PIN_BACKLIGHT, Config::BACKLIGHT_LEDC_CHANNEL);
    app.begin();
    uiButton.begin();
    audio.begin();

#ifndef KIMUSIC_NO_AUDIO
    player.setAudio(&audio);   // sem isto o Player conta o tempo sozinho (como na demo)
#endif
    player.setRandomSeed(esp_random());

    bool hasMusic = initSD();
    device.begin();   // brilho, volume e Repetir salvos
    player.begin(library(hasMusic), millis());
    device.resume();  // mesma musica e posicao de quando desligou (pausado)

    log_i("Pronto em %lu ms | heap livre %u | PSRAM livre %u",
                  millis(), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
}

void loop()
{
    screen.update();
    bool active = app.poll(millis());
    view.poll(millis());

    if (active) {
        device.activity(millis());   // adia escurecer/apagar a tela
    }
    device.update(millis());
    if (uiButton.poll() == ButtonEvent::Click) {
        screen.toggleLayout();
        log_d("Interface trocada (botao BOOT)");
    }

    static uint32_t lastHealth = 0;
    static uint64_t lastBusy = 0;
    if (millis() - lastHealth >= Config::HEALTH_LOG_MS) {
        uint32_t span = millis() - lastHealth;
        lastHealth = millis();
        uint64_t busy = audio.busyUs();
        unsigned load = (unsigned)((busy - lastBusy) / 10 / span);   // us / (ms * 1000) * 100 = %
        lastBusy = busy;
        log_i("Saude: %lu min | heap livre %u (min %u) | PSRAM livre %u | underruns %u | erros SD %u",
              millis() / 60000, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
              (unsigned)ESP.getFreePsram(), (unsigned)audio.underruns(), (unsigned)BusStats::sdErrors);
        // Maior tempo de cada caminho desde a ultima linha (ms); os maximos voltam a zero.
        log_i("Saude: CPU nucleo 0 (audio) %u%% @ %u MHz | max ms: tela %.1f, sdread %.1f, capa %.1f, catalogo %.1f",
              load, (unsigned)getCpuFrequencyMhz(),
              BusStats::maxUs[BusStats::Screen] / 1000.0f, BusStats::maxUs[BusStats::SdRead] / 1000.0f,
              BusStats::maxUs[BusStats::Cover] / 1000.0f, BusStats::maxUs[BusStats::Catalog] / 1000.0f);
        for (int i = 0; i < BusStats::PATH_COUNT; i++) BusStats::maxUs[i] = 0;
    }

    if (device.takeCardChanged()) {   // voltou do modo USB: remonta o SD (o FAT em cache esta velho)
        SD.end();
        player.begin(library(initSD()), millis());
        device.resume();
        screen.hideMessage();
        app.discardInput();   // o aperto que saiu do modo USB nao vale como comando
    }
    delay(5);   // botoes tem debounce de 30 ms e o encoder e por interrupcao: 200 Hz basta
}
