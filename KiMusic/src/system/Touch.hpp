// =============================================================================
//  system/Touch.hpp  -  Toque capacitivo FT6206/FT6336 (I2C, endereco 0x38)
// -----------------------------------------------------------------------------
//  Driver minimo (3 registradores) registrado na LVGL como ponteiro. Sem pino
//  de interrupcao: a LVGL consulta a cada 30 ms. O RST do toque vai junto com o
//  RST da tela (GPIO 14).
//
//  Desligado por padrao: enquanto setEnabled(false), a leitura devolve sempre
//  "solto" e nada na tela e tocado sem querer. Quem liga e o InputRouter (FN ou
//  menu aberto); o LED do FN acompanha.
// =============================================================================
#ifndef SYSTEM_TOUCH_HPP
#define SYSTEM_TOUCH_HPP

#include <lvgl.h>

class Touch
{
    public:
        // Procura o chip e registra o dispositivo na LVGL. Chamar depois de
        // screen.init() e Wire.begin(). Devolve false se o chip nao respondeu.
        bool begin();

        void setEnabled(bool on) { enabled = on; }
        bool takeActivity() { bool a = activity; activity = false; return a; }   // tocou desde a ultima vez

    private:
        lv_indev_drv_t driver;
        bool present = false;
        volatile bool enabled = false;
        volatile bool activity = false;

        static void read(lv_indev_drv_t *drv, lv_indev_data_t *data);
};

#endif
