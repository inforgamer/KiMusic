// =============================================================================
//  system/Device.hpp  -  Brilho, desligar, bateria e ajustes salvos
// -----------------------------------------------------------------------------
//  Implementa DeviceControl (usado pelo Menu e pelo InputRouter): brilho, apagar
//  a tela (a musica continua) e desligar. Tambem guarda os ajustes na memoria
//  flash (NVS, biblioteca Preferences), para voltarem iguais ao ligar:
//    brilho, volume, Repetir, Aleatorio, ReplayGain e a musica/posicao atual
//    (gravados em saveSettings(): ao pausar, trocar de musica, desligar e a cada
//    Config::RESUME_SAVE_MS tocando; nunca a cada segundo, para nao gastar a flash).
//  E mostra a bateria (medidor MAX17048 no I2C) e liga o modo USB.
// =============================================================================
#ifndef SYSTEM_DEVICE_HPP
#define SYSTEM_DEVICE_HPP

#include <Preferences.h>

#include "Config.hpp"
#include "core/DeviceControl.hpp"
#include "core/Player.hpp"
#include "core/AudioBackend.hpp"
#include "view/Screen.hpp"

class Device : public DeviceControl
{
    public:
        // usbExitPin: botao que sai do modo USB sem ejetar (Anterior).
        Device(Screen &screen, Player &player, AudioBackend &audio, uint8_t powerButtonPin,
               uint8_t usbExitPin);

        // Le os ajustes salvos e aplica brilho, volume e Repetir.
        // Chamar depois de screen.init() e antes de player.begin().
        void begin();

        // Volta para a musica e a posicao gravadas (pausado). Chamar depois de player.begin().
        void resume();

        // Chamar no loop: le a bateria a cada Config::BATTERY_PERIOD_MS e desliga se acabar;
        // sem mexer por Config::SCREEN_DIM_MS escurece e por SCREEN_OFF_MS apaga a tela.
        void update(uint32_t nowMs);
        void activity(uint32_t nowMs);   // botao ou coroa: tela volta ao brilho normal
        bool batteryLow() const { return battery >= 0 && battery <= Config::BATTERY_LOW_PERCENT; }

        // true uma vez depois do modo USB: o PC pode ter mudado o cartao inteiro.
        bool takeCardChanged() { bool c = cardChanged; cardChanged = false; return c; }

        // ---- DeviceControl ----
        int brightness() const override { return brightnessPercent; }
        void setBrightness(int percent) override;
        void screenOff() override;
        void screenOn() override;
        bool isScreenOff() const override { return screenIsOff; }
        void saveSettings() override;
        void usbMode() override;
        void powerOff() override;

    private:
        static constexpr int BRIGHTNESS_DEFAULT = Config::SCREEN_BRIGHTNESS_DEFAULT;   // vale ate o 1o ajuste salvo
        static constexpr uint32_t BATTERY_NOTICE_MS = 2000;   // "Bateria fraca" ao acender a tela

        Screen &screen;
        Player &player;
        AudioBackend &audio;
        uint8_t powerButtonPin;
        uint8_t usbExitPin;
        bool gauge = false;          // medidor de bateria respondeu
        bool batteryRead = false;    // ja leu uma vez
        uint32_t lastBatteryMs = 0;
        int battery = -1;            // ultima leitura (%), -1 = sem medidor
        bool charging = false;       // CHRG do TP4056 em LOW
        bool cardChanged = false;
        uint32_t lastActivity = 0;
        size_t savedTrack = (size_t)-1;   // ultima musica gravada (troca -> grava)
        bool savedPlaying = false;
        uint32_t savedAt = 0;
        bool dimmed = false;
        Preferences prefs;
        int brightnessPercent = BRIGHTNESS_DEFAULT;
        bool screenIsOff = false;
};

#endif
