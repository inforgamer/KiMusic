// =============================================================================
//  system/FuelGauge.cpp  -  Implementacao (ver FuelGauge.hpp)
// =============================================================================
#include "system/FuelGauge.hpp"

#include <Wire.h>

static constexpr uint8_t ADDRESS = 0x36;
static constexpr uint8_t REG_SOC = 0x04;     // byte alto = %, byte baixo = 1/256 %

// Le um registrador de 16 bits (MSB primeiro). -1 se o chip nao respondeu.
static int32_t readRegister(uint8_t reg)
{
    Wire.beginTransmission(ADDRESS);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDRESS, (uint8_t)2) != 2) {
        return -1;
    }
    uint16_t high = Wire.read();
    return (int32_t)((high << 8) | Wire.read());
}

bool FuelGauge::present()
{
    Wire.beginTransmission(ADDRESS);
    return Wire.endTransmission() == 0;
}

int FuelGauge::percent()
{
    int32_t soc = readRegister(REG_SOC);
    if (soc < 0) {
        return -1;
    }
    int p = (int)(soc >> 8);
    return p > 100 ? 100 : p;   // o chip pode passar de 100% com a celula cheia
}

