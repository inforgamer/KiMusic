// =============================================================================
//  system/FuelGauge.hpp  -  Medidor de bateria MAX17048 (I2C, endereco 0x36)
// -----------------------------------------------------------------------------
//  O chip calcula a carga sozinho (modelo da celula LiPo), entao basta ler o
//  registrador SOC. Driver minimo: um registrador, sem biblioteca.
//  O Wire ja deve estar iniciado (main.cpp).
// =============================================================================
#ifndef SYSTEM_FUELGAUGE_HPP
#define SYSTEM_FUELGAUGE_HPP

namespace FuelGauge
{
    bool present();     // o chip respondeu no I2C
    int percent();      // 0..100, ou -1 se o chip nao respondeu
}

#endif
