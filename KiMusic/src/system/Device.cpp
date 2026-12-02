// =============================================================================
//  system/Device.cpp  -  Implementacao (ver Device.hpp)
// =============================================================================
#include "system/Device.hpp"
#include "system/Power.hpp"
#include "system/UsbDisk.hpp"
#include "system/FuelGauge.hpp"
#include "Config.hpp"

#include <driver/gpio.h>

// Chaves na NVS (maximo 15 caracteres).
static constexpr const char *PREFS_NAMESPACE = "kimusic";
static constexpr const char *KEY_BRIGHTNESS  = "brightness";
static constexpr const char *KEY_VOLUME      = "volume";
static constexpr const char *KEY_REPEAT      = "repeat";
static constexpr const char *KEY_REPLAYGAIN  = "replaygain";
static constexpr const char *KEY_SHUFFLE     = "shuffle";
static constexpr const char *KEY_TRACK       = "track";      // caminho da musica
static constexpr const char *KEY_POSITION    = "position";   // segundos

Device::Device(Screen &s, Player &p, AudioBackend &a, uint8_t buttonPin, uint8_t usbExit)
    : screen(s), player(p), audio(a), powerButtonPin(buttonPin), usbExitPin(usbExit) {}

void Device::begin()
{
    prefs.begin(PREFS_NAMESPACE, false);
    pinMode(Config::PIN_CHARGING, INPUT_PULLUP);
    gauge = FuelGauge::present();
    if (!gauge) {
        log_w("Medidor de bateria (MAX17048) nao encontrado: sem %%");
    }

    brightnessPercent = prefs.getUChar(KEY_BRIGHTNESS, BRIGHTNESS_DEFAULT);
    screen.setBrightness(brightnessPercent);

    player.setVolume(prefs.getUChar(KEY_VOLUME, Player::VOLUME_DEFAULT));

    uint8_t repeat = prefs.getUChar(KEY_REPEAT, (uint8_t)RepeatMode::Off);
    if (repeat <= (uint8_t)RepeatMode::One) {
        player.setRepeat((RepeatMode)repeat);
    }

    uint8_t rg = prefs.getUChar(KEY_REPLAYGAIN, (uint8_t)ReplayGainMode::Album);
    player.setReplayGain(rg <= (uint8_t)ReplayGainMode::Album ? (ReplayGainMode)rg : ReplayGainMode::Album);

    log_i("Ajustes: brilho %d%%, volume %d, repetir %s, ReplayGain %s",
                  brightnessPercent, player.volume(), repeatModeName(player.repeat()),
                  replayGainName(player.replayGain()));
}

void Device::resume()
{
    uint8_t shuffle = prefs.getUChar(KEY_SHUFFLE, (uint8_t)ShuffleMode::Off);
    if (shuffle <= (uint8_t)ShuffleMode::All) {
        player.setShuffle((ShuffleMode)shuffle);   // a lista do boot ja e a geral
    }
    String track = prefs.getString(KEY_TRACK, "");
    uint32_t pos = prefs.getUInt(KEY_POSITION, 0);
    if (player.resume(track.c_str(), pos)) {
        log_i("Retomando %s em %u s", track.c_str(), (unsigned)player.elapsed());
    }
    savedTrack = player.trackIndex();
}

void Device::setBrightness(int percent)
{
    if (percent < BRIGHTNESS_MIN) percent = BRIGHTNESS_MIN;
    if (percent > BRIGHTNESS_MAX) percent = BRIGHTNESS_MAX;
    if (percent == brightnessPercent) {
        return;
    }
    brightnessPercent = percent;
    screen.setBrightness(percent);   // gravado em saveSettings() (Menu / InputRouter), nao a cada passo
}

void Device::activity(uint32_t nowMs)
{
    lastActivity = nowMs;
    if (dimmed && !screenIsOff) {
        dimmed = false;
        screen.setBrightness(brightnessPercent);
    }
}

void Device::update(uint32_t nowMs)
{
    // Retomar: grava ao trocar de musica, ao pausar e a cada RESUME_SAVE_MS tocando.
    bool playing = player.isPlaying();
    if (player.trackIndex() != savedTrack || (savedPlaying && !playing) ||
        (playing && nowMs - savedAt >= Config::RESUME_SAVE_MS)) {
        saveSettings();
        savedTrack = player.trackIndex();
        savedAt = nowMs;
    }
    savedPlaying = playing;

    uint32_t idle = nowMs - lastActivity;
    if (!screenIsOff && Config::SCREEN_OFF_MS && idle >= Config::SCREEN_OFF_MS) {
        screenOff();
    } else if (!screenIsOff && !dimmed && Config::SCREEN_DIM_MS && idle >= Config::SCREEN_DIM_MS) {
        dimmed = true;
        if (brightnessPercent > Config::SCREEN_DIM_PERCENT) screen.setBrightness(Config::SCREEN_DIM_PERCENT);
    }

    bool nowCharging = digitalRead(Config::PIN_CHARGING) == LOW;
    if (nowCharging != charging) {
        charging = nowCharging;
        screen.setBattery(battery, charging);
    }

    if (!gauge || (batteryRead && nowMs - lastBatteryMs < Config::BATTERY_PERIOD_MS)) {
        return;
    }
    batteryRead = true;
    lastBatteryMs = nowMs;

    int percent = FuelGauge::percent();
    battery = percent;
    screen.setBattery(percent, charging);
    if (percent >= 0 && percent < Config::BATTERY_SHUTDOWN_PERCENT) {
        log_w("Bateria em %d%%: desligando", percent);
        if (screenIsOff) {
            screenOn();
        }
        screen.showMessage("Bateria fraca\nDesligando...");
        delay(1500);
        powerOff();   // salva os ajustes antes
    }
}

void Device::usbMode()
{
    log_i("Modo USB (o cartao vira pendrive no PC)");
    setCpuFrequencyMhz(Config::CPU_MHZ);   // pode ter vindo da tela apagada
    audio.stop();
    saveSettings();
    if (screenIsOff) {
        screen.wakeUp(brightnessPercent);
    }
    screen.showMessage("Modo USB\nEjete no PC para sair\n(ou aperte Anterior)");
    UsbDisk::run(usbExitPin);
    screen.showMessage("Lendo o cartao...");
    cardChanged = true;   // o loop remonta o SD e recarrega as musicas (ver main.cpp)
}

void Device::screenOff()
{
    if (screenIsOff) {
        return;
    }
    log_i("Tela apagada (a musica continua)");
    screenIsOff = true;
    dimmed = false;
    screen.powerDown();
    setCpuFrequencyMhz(Config::SCREEN_OFF_CPU_MHZ);   // so o audio roda: menos consumo
}

void Device::screenOn()
{
    if (!screenIsOff) {
        return;
    }
    log_i("Tela acesa");
    setCpuFrequencyMhz(Config::CPU_MHZ);
    screenIsOff = false;
    lastActivity = millis();
    screen.wakeUp(brightnessPercent);
    if (batteryLow() && !charging) {
        screen.showNotice("Bateria fraca", BATTERY_NOTICE_MS);
    }
}

void Device::saveSettings()
{
    prefs.putUChar(KEY_BRIGHTNESS, (uint8_t)brightnessPercent);
    prefs.putUChar(KEY_VOLUME, (uint8_t)player.volume());
    prefs.putUChar(KEY_REPEAT, (uint8_t)player.repeat());
    prefs.putUChar(KEY_REPLAYGAIN, (uint8_t)player.replayGain());
    prefs.putUChar(KEY_SHUFFLE, (uint8_t)player.shuffle());
    if (player.trackCount() > 0) {
        std::string path = player.tracks().path(player.trackIndex());
        if (!path.empty()) {   // demo (sem SD) nao tem arquivo
            prefs.putString(KEY_TRACK, path.c_str());
            prefs.putUInt(KEY_POSITION, player.elapsed());
        }
    }
}

void Device::powerOff()
{
    log_i("Desligando...");

    audio.stop();                       // DAC e amplificador mudos (GPIO 39 em LOW)
    gpio_hold_en((gpio_num_t)Config::PIN_DAC_MUTE);   // continua LOW no deep sleep (Power::sleep liga o hold)
    saveSettings();
    prefs.end();

    if (screenIsOff) {
        screen.wakeUp(brightnessPercent);   // para mostrar a mensagem
    }
    screen.showMessage("Desligando...");
    delay(800);
    screen.powerDown();                 // apaga a luz de fundo e poe o display para dormir

    Power::sleep(powerButtonPin);       // nao retorna
}
