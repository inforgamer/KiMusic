// =============================================================================
//  system/Power.cpp  -  Implementacao (ver Power.hpp)
// =============================================================================
#include "system/Power.hpp"
#include "Config.hpp"

#include <Arduino.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <driver/gpio.h>

namespace Power
{

static int modulesPin = -1;   // definido por modulesOn()

void modulesOn(uint8_t switchPin)
{
    modulesPin = switchPin;
    pinMode(switchPin, OUTPUT);
    digitalWrite(switchPin, Config::MODULES_POWER_ON);
    gpio_hold_dis((gpio_num_t)switchPin);   // estava preso em "desligado" durante o deep sleep
    delay(50);   // display, SD e DAC estabilizam antes do primeiro comando
}

static void modulesOff()
{
    if (modulesPin < 0) {
        return;   // ainda desligados (handleWakeup voltando a dormir): o hold continua valendo
    }
    digitalWrite(modulesPin, Config::MODULES_POWER_ON ? LOW : HIGH);
    // Mantem desligado no deep sleep (alem do resistor no gate).
    gpio_hold_en((gpio_num_t)modulesPin);
    gpio_deep_sleep_hold_en();
}

void handleWakeup(uint8_t buttonPin, uint32_t holdMs)
{
    if (esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_EXT0) {
        return;   // ligou a alimentacao ou RESET: liga direto
    }

    // No deep sleep o pino ficou com o RTC; devolve para o GPIO normal.
    rtc_gpio_deinit((gpio_num_t)buttonPin);
    pinMode(buttonPin, INPUT_PULLUP);

    uint32_t start = millis();
    while (millis() - start < holdMs) {
        if (digitalRead(buttonPin) == HIGH) {
            sleep(buttonPin);   // soltou antes do tempo: volta a dormir
        }
        delay(10);
    }
    // Segurou o tempo todo: segue o setup() e liga.
}

void sleep(uint8_t buttonPin)
{
    // Espera soltar o botao (senao o chip acordaria na hora, ainda apertado).
    pinMode(buttonPin, INPUT_PULLUP);
    uint32_t releasedSince = millis();
    while (millis() - releasedSince < 100) {
        if (digitalRead(buttonPin) == LOW) {
            releasedSince = millis();
        }
        delay(5);
    }

    log_i("Desligado. Segure Energia 2 s para ligar.");
    Serial.flush();

    modulesOff();

    // Acorda quando o botao (ligado ao GND) for para LOW.
    rtc_gpio_pullup_en((gpio_num_t)buttonPin);
    rtc_gpio_pulldown_dis((gpio_num_t)buttonPin);
    esp_sleep_enable_ext0_wakeup((gpio_num_t)buttonPin, 0);
    esp_deep_sleep_start();
}

} // namespace Power
