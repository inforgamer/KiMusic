// =============================================================================
//  system/Power.hpp  -  Ligar e desligar pelo botao central
// -----------------------------------------------------------------------------
//  "Desligado" = deep sleep do ESP32-S3 (consumo de microamperes no chip).
//  Quem acorda o chip e o proprio botao central (GPIO 5, pino RTC).
//
//    Ligado    -> Menu > Configuracoes > Desligar -> Device::powerOff() -> Power::sleep()
//    Desligado -> apertar     -> o chip acorda e roda o setup()
//                 -> Power::handleWakeup(): se o botao nao ficar 2 s apertado,
//                    volta a dormir sem ligar a tela (toque acidental)
//
//  Ligar a alimentacao (bateria/USB) ou apertar RESET liga direto, sem os 2 s.
//
//  Display, SD e DAC ficam atras de uma chave de carga (MOSFET canal P no
//  GPIO 4, ver Documentação/Pinagem.md): ligada no setup(), cortada antes de
//  dormir. Sem o MOSFET montado o pino so fica solto (nada muda).
// =============================================================================
#ifndef SYSTEM_POWER_HPP
#define SYSTEM_POWER_HPP

#include <stdint.h>

namespace Power
{
    // Chamar no inicio do setup(), antes de iniciar a tela.
    // Se o chip acordou pelo botao e ele foi solto antes de holdMs, volta a dormir.
    void handleWakeup(uint8_t buttonPin, uint32_t holdMs);

    // Liga a chave dos modulos (LOW = MOSFET canal P conduz) e espera eles subirem.
    // Chamar depois de handleWakeup() e antes de iniciar a tela e o SD.
    void modulesOn(uint8_t switchPin);

    // Espera o botao ser solto e entra em deep sleep (acorda pelo botao). Nao retorna.
    [[noreturn]] void sleep(uint8_t buttonPin);
}

#endif
