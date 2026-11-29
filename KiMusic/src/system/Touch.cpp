// =============================================================================
//  system/Touch.cpp  -  Implementacao (ver Touch.hpp)
// =============================================================================
#include "system/Touch.hpp"

#include <Wire.h>

static constexpr uint8_t ADDRESS = 0x38;
static constexpr uint8_t REG_TOUCHES = 0x02;   // 0x02: n de toques; 0x03..0x06: X e Y do 1o
static constexpr int PANEL_W = 240;            // o painel le em retrato (240 x 320)

bool Touch::begin()
{
    Wire.beginTransmission(ADDRESS);
    present = Wire.endTransmission() == 0;

    lv_indev_drv_init(&driver);
    driver.type = LV_INDEV_TYPE_POINTER;
    driver.read_cb = read;
    driver.user_data = this;
    lv_indev_drv_register(&driver);
    return present;
}

void Touch::read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    Touch *self = static_cast<Touch *>(drv->user_data);
    data->state = LV_INDEV_STATE_REL;
    if (!self->present || !self->enabled) {
        return;
    }

    uint8_t r[5];
    Wire.beginTransmission(ADDRESS);
    Wire.write(REG_TOUCHES);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(ADDRESS, (uint8_t)5) != 5) {
        return;
    }
    for (uint8_t &b : r) b = Wire.read();
    if ((r[0] & 0x0F) == 0) {
        return;
    }
    int x = ((r[1] & 0x0F) << 8) | r[2];
    int y = ((r[3] & 0x0F) << 8) | r[4];

    // shortcut: retrato -> paisagem para tft.setRotation(1) sem calibrar; se o toque
    // sair espelhado ou deslocado, medir os 4 cantos e trocar estas duas linhas.
    data->point.x = y;
    data->point.y = PANEL_W - 1 - x;
    data->state = LV_INDEV_STATE_PR;
    self->activity = true;
}
