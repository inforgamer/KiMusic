// =============================================================================
//  system/Power.hpp  -  Ligar e desligar pela chave de energia
// -----------------------------------------------------------------------------
//  "Desligado" = deep sleep do ESP32-S3 (consumo de microamperes no chip).
//  Quem acorda o chip e a tecla Energia (GPIO 5, pino RTC).
//
//    Ligado    -> segurar a Energia 2 s (ou Menu > Configuracoes > Desligar) -> Device::powerOff()
//    Desligado -> apertar a Energia -> o chip acorda e roda o setup()
//                 -> Power::handleWakeup(): se ela nao ficar 2 s apertada,
//                    volta a dormir sem ligar a tela (toque acidental)
//
//  Ligar a alimentacao (bateria/USB) ou apertar RESET liga direto, sem os 2 s.
//
//  Display, SD, DAC e amplificador ficam atras de uma chave de carga (GPIO 1,
//  nivel Config::MODULES_POWER_ON, ver Documentação/Pinagem.md): ligada no setup(),
//  cortada antes de dormir. Sem a chave montada o pino so fica solto (nada muda).
// =============================================================================
#ifndef SYSTEM_POWER_HPP
#define SYSTEM_POWER_HPP

#include <stdint.h>

namespace Power
{
    // Chamar no inicio do setup(), antes de iniciar a tela.
    // Se o chip acordou pelo botao e ele foi solto antes de holdMs, volta a dormir.
    void handleWakeup(uint8_t buttonPin, uint32_t holdMs);

    // Liga a chave dos modulos (Config::MODULES_POWER_ON) e espera eles subirem.
    // Chamar depois de handleWakeup() e antes de iniciar a tela e o SD.
    void modulesOn(uint8_t switchPin);

    // Espera o botao ser solto e entra em deep sleep (acorda pelo botao). Nao retorna.
    [[noreturn]] void sleep(uint8_t buttonPin);
}

#endif
