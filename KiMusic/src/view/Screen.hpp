// =============================================================================
//  view/Screen.hpp  -  Display (ILI9341 2,8" ou ST7796 3,5") + LVGL
// -----------------------------------------------------------------------------
//  Unica classe que mexe no display. O que ela desenha:
//    - tela de musica: a fita cassete (view/Cassette, variantes A e B)
//    - capa: decodificada em COVER_SIZE e reduzida a metade para a etiqueta da fita
//    - menu sobreposto (linhas tocaveis quando o toque esta ligado)
//    - aviso curto (toast) e mensagem de tela cheia
//    - brilho da luz de fundo (PWM no pino LED)
//
//  Textos chegam em UTF-8; as fontes em src/fonts tem os acentos (Latin-1).
// =============================================================================
#ifndef VIEW_SCREEN_HPP
#define VIEW_SCREEN_HPP

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <lvgl.h>

#include "CoverDecoder.hpp"
#include "core/Types.hpp"
#include "view/Cassette.hpp"

class Screen
{
    public:
        static constexpr int MENU_ROWS = 7;   // linhas visiveis do menu

        // ---- Ciclo de vida ----
        void init();      // display, LVGL, fita e menu
        void update();    // chamar no loop: avanca o relogio do LVGL e redesenha

        // ---- Energia e luz de fundo ----
        // Liga o PWM do pino LED do display (comeca apagado ate setBrightness).
        void initBacklight(uint8_t pin, uint8_t ledcChannel);
        void setBrightness(int percent);     // 0..100
        void showMessage(const char *text);  // tela cheia, desenhada na hora (ex.: "Desligando...")
        void hideMessage();
        void powerDown();                    // apaga a luz e poe o controlador para dormir
        void wakeUp(int brightness);         // acorda o controlador, redesenha e reacende a luz

        // ---- Tela de musica ----
        void setMusicInfo(const char *title, const char *artist, const char *album);
        void setVolume(int volume);
        void setProgress(uint32_t elapsed, uint32_t duration);
        void setStatus(bool playing);
        void setBattery(int percent);        // -1 = sem medidor
        void setModes(ShuffleMode shuffle, RepeatMode repeat);
        void setControls(bool locked, bool touch);
        void toggleLayout() { cassette.toggleVariant(); }   // depuracao: fita A <-> B
        void showNotice(const char *text);   // aviso curto embaixo, some sozinho

        // ---- Capa ----
        // Quem chama decodifica a imagem em coverBuffer() e depois chama showCover(true).
        uint16_t *coverBuffer() { return reinterpret_cast<uint16_t *>(coverPixels); }   // depois de init()
        void showCover(bool visible);

        // ---- Menu ----
        // rows[0..count) sao as linhas visiveis; selected e a linha destacada (-1 = nenhuma).
        void showMenu(const char *title, const char *const *rows, int count, int selected);
        void hideMenu();
        int takeTappedRow();                 // linha tocada desde a ultima chamada (-1 = nenhuma)

    private:
#ifdef KIMUSIC_TELA_35
        static constexpr int BUFFER_LINES = 40;   // linhas do buffer de desenho do LVGL (480 x 40 x 2 = 38 KB)
#else
        static constexpr int BUFFER_LINES = 20;
#endif
        static constexpr uint32_t NOTICE_MS = 1500;
        static constexpr uint32_t FAST_REFRESH_MS = 30;    // = LV_DISP_DEF_REFR_PERIOD
        static constexpr uint32_t IDLE_REFRESH_MS = 80;    // so tocando (carreteis a ~12 quadros/s)
        static constexpr uint32_t ACTIVE_MS = 2000;        // depois do ultimo comando, volta ao lento

        TFT_eSPI tft = TFT_eSPI();

        lv_disp_draw_buf_t drawBuffer;
        lv_disp_drv_t displayDriver;
        lv_color_t *buffer = nullptr;   // RAM interna com DMA; um so: o flush (pushColors) e bloqueante
        uint32_t lastTick = 0;

        int backlightChannel = -1;   // canal LEDC da luz de fundo (-1 = sem controle)
        bool awake = true;
        lv_obj_t *messageOverlay = nullptr;
        lv_obj_t *noticeLabel = nullptr;
        uint32_t noticeAt = 0;
        uint32_t activeAt = 0;       // ultimo menu/aviso/volume (desenho rapido por ACTIVE_MS)
        uint32_t refreshMs = FAST_REFRESH_MS;

        Cassette cassette;
        lv_color_t *coverPixels = nullptr;   // capa decodificada (COVER_SIZE x COVER_SIZE); na PSRAM se houver

        // Menu: painel com MENU_ROWS linhas fixas (a lista rola por cima delas).
        lv_obj_t *menuPanel = nullptr;
        lv_obj_t *menuTitle = nullptr;
        lv_obj_t *menuRows[MENU_ROWS] = {};
        volatile int tappedRow = -1;

        void createMenu();
        static void onRowTapped(lv_event_t *e);

        static void flushDisplay(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color);
        static void toDisplayText(const char *utf8, char *out, size_t size);
};

#endif
