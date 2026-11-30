// =============================================================================
//  system/Device.cpp  -  Implementacao (ver Device.hpp)
// =============================================================================
#include "system/Device.hpp"
#include "system/Power.hpp"
#include "system/UsbDisk.hpp"
#include "system/FuelGauge.hpp"
#include "Config.hpp"

// Chaves na NVS (maximo 15 caracteres).
static constexpr const char *PREFS_NAMESPACE = "kimusic";
static constexpr const char *KEY_BRIGHTNESS  = "brightness";
static constexpr const char *KEY_VOLUME      = "volume";
static constexpr const char *KEY_REPEAT      = "repeat";
static constexpr const char *KEY_REPLAYGAIN  = "replaygain";

Device::Device(Screen &s, Player &p, AudioBackend &a, uint8_t buttonPin, uint8_t usbExit)
    : screen(s), player(p), audio(a), powerButtonPin(buttonPin), usbExitPin(usbExit) {}

void Device::begin()
{
    prefs.begin(PREFS_NAMESPACE, false);
    gauge = FuelGauge::present();
    if (!gauge) {
        Serial.println("Medidor de bateria (MAX17048) nao encontrado: sem %");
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

    Serial.printf("Ajustes: brilho %d%%, volume %d, repetir %s, ReplayGain %s\r\n",
                  brightnessPercent, player.volume(), repeatModeName(player.repeat()),
                  replayGainName(player.replayGain()));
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
    uint32_t idle = nowMs - lastActivity;
    if (!screenIsOff && Config::SCREEN_OFF_MS && idle >= Config::SCREEN_OFF_MS) {
        screenOff();
    } else if (!screenIsOff && !dimmed && Config::SCREEN_DIM_MS && idle >= Config::SCREEN_DIM_MS) {
        dimmed = true;
        if (brightnessPercent > Config::SCREEN_DIM_PERCENT) screen.setBrightness(Config::SCREEN_DIM_PERCENT);
    }

    if (!gauge || (batteryRead && nowMs - lastBatteryMs < Config::BATTERY_PERIOD_MS)) {
        return;
    }
    batteryRead = true;
    lastBatteryMs = nowMs;

    int percent = FuelGauge::percent();
    screen.setBattery(percent);
    if (percent >= 0 && percent < Config::BATTERY_SHUTDOWN_PERCENT) {
        Serial.printf("Bateria em %d%%: desligando\r\n", percent);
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
    Serial.println("Modo USB (o cartao vira pendrive no PC)");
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
    Serial.println("Tela apagada (a musica continua)");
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
    Serial.println("Tela acesa");
    setCpuFrequencyMhz(Config::CPU_MHZ);
    screenIsOff = false;
    lastActivity = millis();
    screen.wakeUp(brightnessPercent);
}

void Device::saveSettings()
{
    prefs.putUChar(KEY_BRIGHTNESS, (uint8_t)brightnessPercent);
    prefs.putUChar(KEY_VOLUME, (uint8_t)player.volume());
    prefs.putUChar(KEY_REPEAT, (uint8_t)player.repeat());
    prefs.putUChar(KEY_REPLAYGAIN, (uint8_t)player.replayGain());
}

void Device::powerOff()
{
    Serial.println("Desligando...");

    audio.stop();                       // silencia o DAC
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
