// =============================================================================
//  view/Screen.cpp  -  Implementacao (ver Screen.hpp)
// =============================================================================
#include "view/Screen.hpp"
#include "Config.hpp"
#include "system/BusStats.hpp"
#include "view/Ui.hpp"

#include <esp_heap_caps.h>

#include <string.h>

// -----------------------------------------------------------------------------
//  Driver do display: o LVGL chama flushDisplay com um retangulo pronto.
// -----------------------------------------------------------------------------

void Screen::flushDisplay(
    lv_disp_drv_t *disp,
    const lv_area_t *area,
    lv_color_t *color
)
{
    Screen *screen = static_cast<Screen *>(disp->user_data);

    uint32_t width = area->x2 - area->x1 + 1;
    uint32_t height = area->y2 - area->y1 + 1;

    uint32_t waitStart = micros();
    screen->tft.startWrite();   // SPI.beginTransaction: espera o SD soltar o barramento
    BusStats::note(BusStats::Screen, micros() - waitStart);
    screen->tft.setAddrWindow(area->x1, area->y1, width, height);
    // LV_COLOR_16_SWAP = 1: o LVGL ja entrega as cores com bytes trocados.
    screen->tft.pushColors((uint16_t *)&color->full, width * height, false);
    screen->tft.endWrite();

    lv_disp_flush_ready(disp);
}

// As fontes (src/fonts) tem ASCII, Latin-1 (acentos, c cedilha) e aspas/travessao
// tipograficos. O resto vira '?' (a LVGL nao desenharia nada) e UTF-8 invalido e corrigido.
static bool inFont(uint32_t cp)
{
    return (cp >= 0x20 && cp <= 0x7E) || (cp >= 0xA0 && cp <= 0xFF) ||
           cp == 0x2013 || cp == 0x2014 || cp == 0x2018 || cp == 0x2019 ||
           cp == 0x201C || cp == 0x201D || cp == 0x2022 || cp == '\n' ||
           (cp >= 0xF000 && cp <= 0xF8FF);   // LV_SYMBOL_* (FontAwesome)
}

void Screen::toDisplayText(const char *utf8, char *out, size_t size)
{
    const uint8_t *in = (const uint8_t *)utf8;
    size_t n = 0;

    while (*in) {
        uint32_t cp;
        int extra;
        const uint8_t *start = in;
        if (*in < 0x80)                { cp = *in; extra = 0; }
        else if ((*in & 0xE0) == 0xC0) { cp = *in & 0x1F; extra = 1; }
        else if ((*in & 0xF0) == 0xE0) { cp = *in & 0x0F; extra = 2; }
        else if ((*in & 0xF8) == 0xF0) { cp = *in & 0x07; extra = 3; }
        else                           { in++; continue; }
        in++;

        for (int i = 0; i < extra; i++) {
            if ((*in & 0xC0) != 0x80) { cp = '?'; break; }
            cp = (cp << 6) | (*in & 0x3F);
            in++;
        }

        bool keep = inFont(cp);
        size_t len = keep ? (size_t)(in - start) : 1;
        if (n + len >= size) {
            break;   // nao corta um caractere no meio
        }
        if (keep) {
            memcpy(out + n, start, len);
        } else {
            out[n] = '?';
        }
        n += len;
    }
    out[n] = '\0';
}

void Screen::init()
{
    tft.init();
    tft.setRotation(Config::SCREEN_ROTATION);
    lv_init();

    // Tamanho vem do driver ja deitado: 320x240 (ILI9341) ou 480x320 (ST7796).
    const uint32_t width = tft.width();
    int lines = BUFFER_LINES;
    while (!(buffer = (lv_color_t *)heap_caps_malloc(width * lines * sizeof(lv_color_t),
                                                     MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL)) && lines > 10) {
        lines -= 10;   // pouca RAM interna: buffer menor (so mais flushes)
    }
    lv_disp_draw_buf_init(&drawBuffer, buffer, nullptr, width * lines);
    // 39 KB (2,8") ou 70 KB (3,5"): so o decodificador e showCover leem, pode ficar na PSRAM.
    coverPixels = (lv_color_t *)heap_caps_malloc_prefer(CoverDecoder::BUFFER_PIXELS * sizeof(lv_color_t), 2,
                                                        MALLOC_CAP_SPIRAM, MALLOC_CAP_DEFAULT);

    lv_disp_drv_init(&displayDriver);
    displayDriver.hor_res = width;
    displayDriver.ver_res = tft.height();
    displayDriver.flush_cb = flushDisplay;
    displayDriver.draw_buf = &drawBuffer;
    displayDriver.user_data = this;
    lv_disp_drv_register(&displayDriver);

    cassette.create(lv_scr_act());
    createMenu();

    noticeLabel = lv_label_create(lv_layer_top());
    lv_obj_set_style_text_font(noticeLabel, Ui::MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_text_color(noticeLabel, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_color(noticeLabel, lv_color_hex(0x202024), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(noticeLabel, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(noticeLabel, lv_color_hex(0xE8732C), LV_PART_MAIN);
    lv_obj_set_style_border_width(noticeLabel, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(noticeLabel, Ui::sy(8), LV_PART_MAIN);
    lv_obj_set_style_pad_hor(noticeLabel, Ui::sx(12), LV_PART_MAIN);
    lv_obj_set_style_pad_ver(noticeLabel, Ui::sy(6), LV_PART_MAIN);
    lv_obj_align(noticeLabel, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(noticeLabel, LV_OBJ_FLAG_HIDDEN);

    lastTick = millis();
}

// -----------------------------------------------------------------------------
//  Luz de fundo e energia
// -----------------------------------------------------------------------------

void Screen::initBacklight(uint8_t pin, uint8_t ledcChannel)
{
    backlightChannel = ledcChannel;
    ledcSetup(ledcChannel, 25000 /* Hz: acima do audivel, nao apita no fone */, 8 /* bits: 0..255 */);
    ledcAttachPin(pin, ledcChannel);
    ledcWrite(ledcChannel, 0);   // apagado ate o brilho salvo ser aplicado
}

void Screen::setBrightness(int percent)
{
    if (backlightChannel < 0) {
        return;
    }
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    ledcWrite(backlightChannel, (uint32_t)percent * 255 / 100);
}

void Screen::showMessage(const char *text)
{
    hideMessage();
    lv_obj_t *overlay = lv_obj_create(lv_layer_top());
    messageOverlay = overlay;
    lv_obj_set_size(overlay, LV_PCT(100), LV_PCT(100));
    lv_obj_center(overlay);
    lv_obj_set_style_radius(overlay, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(overlay, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(overlay, lv_color_black(), LV_PART_MAIN);

    char shown[64];
    toDisplayText(text, shown, sizeof(shown));
    lv_obj_t *label = lv_label_create(overlay);
    lv_label_set_text(label, shown);
    lv_obj_set_style_text_font(label, Ui::LARGE, LV_PART_MAIN);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_center(label);

    lv_refr_now(nullptr);   // desenha agora (o loop pode nao rodar mais)
}

void Screen::hideMessage()
{
    if (messageOverlay) {
        lv_obj_del(messageOverlay);
        messageOverlay = nullptr;
    }
}

void Screen::powerDown()
{
    awake = false;
    cassette.setAwake(false);   // para a animacao dos carreteis
    setBrightness(0);
    tft.writecommand(0x28);   // DISPOFF (mesmo comando no ILI9341 e no ST7796)
    delay(20);
    tft.writecommand(0x10);   // SLPIN (modo de baixo consumo)
    delay(120);
}

void Screen::wakeUp(int brightness)
{
    tft.writecommand(0x11);   // SLPOUT
    delay(120);               // o controlador pede 120 ms antes do proximo comando
    tft.writecommand(0x29);   // DISPON

    awake = true;
    cassette.setAwake(true);
    // Redesenha a tela inteira antes de acender a luz (sem mostrar lixo).
    lv_obj_invalidate(lv_scr_act());
    lv_refr_now(nullptr);
    setBrightness(brightness);
}

// -----------------------------------------------------------------------------
//  Tela de musica
// -----------------------------------------------------------------------------

void Screen::update()
{
    uint32_t now = millis();
    lv_tick_inc(now - lastTick);
    lastTick = now;
    cassette.tick(now);
    if (noticeAt && now - noticeAt >= NOTICE_MS) {
        noticeAt = 0;
        lv_obj_add_flag(noticeLabel, LV_OBJ_FLAG_HIDDEN);
    }
    if (!awake) {
        return;   // tela apagada: nao desenha (wakeUp redesenha tudo)
    }
    // So tocando: ~12 quadros/s (menos SPI disputando com o SD); mexendo: ~33.
    bool busy = now - activeAt < ACTIVE_MS || !lv_obj_has_flag(menuPanel, LV_OBJ_FLAG_HIDDEN);
    uint32_t period = busy ? FAST_REFRESH_MS : IDLE_REFRESH_MS;
    if (period != refreshMs) {
        refreshMs = period;
        lv_timer_set_period(lv_disp_get_default()->refr_timer, period);
    }
    lv_timer_handler();
}

void Screen::setMusicInfo(const char *title, const char *artist, const char *album)
{
    char t[128], a[96], al[96];
    toDisplayText(title, t, sizeof(t));
    toDisplayText(artist, a, sizeof(a));
    toDisplayText(album, al, sizeof(al));
    cassette.setMusicInfo(t, a, al);
}

void Screen::setStatus(bool playing)
{
    cassette.setPlaying(playing);
}

void Screen::setVolume(int volume)
{
    activeAt = millis();
    cassette.setVolume(volume, lastTick ? millis() : 0);
}

void Screen::setProgress(uint32_t elapsed, uint32_t duration)
{
    cassette.setProgress(elapsed, duration);
}

void Screen::setBattery(int percent)
{
    cassette.setBattery(percent);
}

void Screen::setModes(ShuffleMode shuffle, RepeatMode repeat)
{
    cassette.setModes(shuffle, repeat);
}

void Screen::setControls(bool locked, bool touch)
{
    cassette.setControls(locked, touch);
}

void Screen::showNotice(const char *text)
{
    char shown[64];
    toDisplayText(text, shown, sizeof(shown));
    lv_label_set_text(noticeLabel, shown);
    lv_obj_clear_flag(noticeLabel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(noticeLabel);
    noticeAt = millis() | 1;   // nunca 0 (0 = sem aviso)
    activeAt = noticeAt;
}

// -----------------------------------------------------------------------------
//  Capa: COVER_SIZE decodificada -> THUMB (metade) na etiqueta (media de 2x2 pixels)
// -----------------------------------------------------------------------------

static inline uint16_t unswap(uint16_t v) { return (uint16_t)((v >> 8) | (v << 8)); }

void Screen::showCover(bool visible)
{
    if (visible) {
        const int src = CoverDecoder::COVER_SIZE;
        const int dst = Cassette::THUMB;
        static_assert(CoverDecoder::COVER_SIZE == 2 * Cassette::THUMB, "capa = 2x a etiqueta");
        lv_color_t *out = cassette.thumbBuffer();
        for (int y = 0; y < dst; y++) {
            for (int x = 0; x < dst; x++) {
                uint32_t r = 0, g = 0, b = 0;
                for (int dy = 0; dy < 2; dy++) {
                    for (int dx = 0; dx < 2; dx++) {
                        uint16_t p = unswap(coverPixels[(2 * y + dy) * src + 2 * x + dx].full);
                        r += p >> 11;
                        g += (p >> 5) & 0x3F;
                        b += p & 0x1F;
                    }
                }
                uint16_t avg = (uint16_t)(((r / 4) << 11) | ((g / 4) << 5) | (b / 4));
                out[y * dst + x].full = unswap(avg);
            }
        }
    }
    cassette.showThumb(visible);
}

// -----------------------------------------------------------------------------
//  Menu
// -----------------------------------------------------------------------------

void Screen::onRowTapped(lv_event_t *e)
{
    Screen *self = static_cast<Screen *>(lv_event_get_user_data(e));
    lv_obj_t *row = lv_event_get_target(e);
    for (int i = 0; i < MENU_ROWS; i++) {
        if (self->menuRows[i] == row) {
            self->tappedRow = i;
        }
    }
}

int Screen::takeTappedRow()
{
    int row = tappedRow;
    tappedRow = -1;
    return row;
}

void Screen::createMenu()
{
    menuPanel = lv_obj_create(lv_layer_top());
    lv_obj_set_size(menuPanel, Ui::sx(260), Ui::sy(206));
    lv_obj_center(menuPanel);
    lv_obj_set_style_bg_color(menuPanel, lv_color_hex(0x202024), LV_PART_MAIN);
    lv_obj_set_style_border_color(menuPanel, lv_color_hex(0xE8732C), LV_PART_MAIN);
    lv_obj_set_style_text_color(menuPanel, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(menuPanel, Ui::SMALL, LV_PART_MAIN);   // linhas herdam
    lv_obj_set_style_pad_all(menuPanel, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_row(menuPanel, 2, LV_PART_MAIN);
    lv_obj_set_flex_flow(menuPanel, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(menuPanel, LV_OBJ_FLAG_SCROLLABLE);

    menuTitle = lv_label_create(menuPanel);
    lv_obj_set_width(menuTitle, lv_pct(100));
    lv_obj_set_style_text_font(menuTitle, Ui::MEDIUM, LV_PART_MAIN);
    lv_obj_set_style_text_align(menuTitle, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);

    for (int i = 0; i < MENU_ROWS; i++) {
        lv_obj_t *row = lv_label_create(menuPanel);
        lv_obj_set_width(row, lv_pct(100));
        lv_label_set_long_mode(row, LV_LABEL_LONG_DOT);
        lv_obj_set_style_pad_hor(row, 6, LV_PART_MAIN);
        lv_obj_set_style_pad_ver(row, 2, LV_PART_MAIN);
        lv_obj_set_style_radius(row, 4, LV_PART_MAIN);
        lv_obj_set_style_bg_color(row, lv_color_hex(0xE8732C), LV_PART_MAIN);
        // Tocavel: so chega aqui com o toque ligado (Touch devolve "solto" quando desligado).
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(row, onRowTapped, LV_EVENT_CLICKED, this);
        menuRows[i] = row;
    }

    lv_obj_add_flag(menuPanel, LV_OBJ_FLAG_HIDDEN);
}

void Screen::showMenu(const char *title, const char *const *rows, int count, int selected)
{
    char text[64];

    toDisplayText(title, text, sizeof(text));
    lv_label_set_text(menuTitle, text);

    for (int i = 0; i < MENU_ROWS; i++) {
        lv_obj_t *row = menuRows[i];
        if (i >= count) {
            lv_obj_add_flag(row, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        toDisplayText(rows[i], text, sizeof(text));
        lv_label_set_text(row, text);
        lv_obj_set_style_bg_opa(row, i == selected ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_clear_flag(menuPanel, LV_OBJ_FLAG_HIDDEN);
    activeAt = millis();
}

void Screen::hideMenu()
{
    activeAt = millis();
    lv_obj_add_flag(menuPanel, LV_OBJ_FLAG_HIDDEN);
}
