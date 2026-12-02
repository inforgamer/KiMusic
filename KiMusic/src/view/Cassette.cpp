// =============================================================================
//  view/Cassette.cpp  -  Implementacao (ver Cassette.hpp)
// =============================================================================
#include "view/Cassette.hpp"
#include "Config.hpp"
#include "TitleText.hpp"
#include "view/Ui.hpp"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SYMBOL_LOCK "\xEF\x80\xA3"   // FontAwesome 0xF023 (incluido nas fontes 14 e 18)

// ---- Cores ----
static const uint32_t COLOR_BG       = 0x000000;
static const uint32_t COLOR_SHELL    = 0x2B2B2E;   // plastico da fita
static const uint32_t COLOR_EDGE     = 0x4A4A50;   // bordas e contornos
static const uint32_t COLOR_SCREW    = 0x5E5E64;
static const uint32_t COLOR_STICKER  = 0xEFE6CF;   // etiqueta de papel
static const uint32_t COLOR_INK      = 0x1E1B16;
static const uint32_t COLOR_INK_DIM  = 0x7A6E58;
static const uint32_t COLOR_ACCENT   = 0xE8732C;   // faixa laranja
static const uint32_t COLOR_ACCENT_2 = 0xC23B2B;   // faixa vermelha
static const uint32_t COLOR_WINDOW   = 0x121216;
static const uint32_t COLOR_TAPE     = 0x5C3F2C;   // fita marrom
static const uint32_t COLOR_TAPE_RIM = 0x3E2A1E;
static const uint32_t COLOR_HUB      = 0xE6E6E6;
static const uint32_t COLOR_SPOKE    = 0x2B2B2E;
static const uint32_t COLOR_TEXT_DIM = 0x9A9AA0;   // textos secundarios em fundo escuro

using Ui::sx;
using Ui::sy;

// ---- Geometria de cada variante (em 320x240; build() escala para a tela) ----
struct CassetteLayout
{
    lv_area_t shell;                 // corpo da fita
    lv_area_t sticker;               // etiqueta
    lv_area_t window;                // janela entre os carreteis
    lv_coord_t reelLeftX, reelRightX, reelY;
    lv_coord_t tapeMin, tapeMax, hubR;
    lv_point_t thumb;                // canto da capa (absoluto)
    lv_point_t text;                 // titulo / artista / album (absoluto)
    lv_coord_t textWidth;
    bool fullTape;                   // A: fita na tela toda (cabecote, faixas, "A")
};

static const CassetteLayout LAYOUTS[2] = {
    // A: a fita ocupa a tela toda; a etiqueta tem a capa e os textos.
    {{6, 22, 313, 237}, {18, 30, 301, 121}, {70, 128, 249, 196},
     100, 219, 162, 12, 30, 11,
     {24, 36}, {104, 36}, 189, true},
    // B: fita na metade de cima, informacoes numa faixa embaixo (com barra de progresso).
    {{20, 22, 299, 139}, {34, 30, 285, 52}, {92, 62, 227, 122},
     110, 209, 92, 10, 25, 9,
     {10, 150}, {92, 146}, 218, false},
};

static CassetteLayout scaledLayout;   // LAYOUTS[variante] na resolucao da tela

static lv_area_t scaleArea(const lv_area_t &a)
{
    return {sx(a.x1), sy(a.y1), sx(a.x2), sy(a.y2)};
}

static CassetteLayout scaleLayout(const CassetteLayout &in)
{
    CassetteLayout o = in;
    o.shell = scaleArea(in.shell);
    o.sticker = scaleArea(in.sticker);
    o.window = scaleArea(in.window);
    o.reelLeftX = sx(in.reelLeftX);
    o.reelRightX = sx(in.reelRightX);
    o.reelY = sy(in.reelY);
    o.tapeMin = sy(in.tapeMin);
    o.tapeMax = sy(in.tapeMax);
    o.hubR = sy(in.hubR);
    o.thumb = {sx(in.thumb.x), sy(in.thumb.y)};
    o.text = {sx(in.text.x), sy(in.text.y)};
    o.textWidth = sx(in.textWidth);
    return o;
}

static lv_obj_t *box(lv_obj_t *parent, const lv_area_t &a, uint32_t color, lv_coord_t radius)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, a.x1, a.y1);
    lv_obj_set_size(o, a.x2 - a.x1 + 1, a.y2 - a.y1 + 1);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(o, radius, LV_PART_MAIN);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static lv_obj_t *circle(lv_obj_t *parent, lv_coord_t cx, lv_coord_t cy, lv_coord_t r, uint32_t color)
{
    lv_area_t a = {(lv_coord_t)(cx - r), (lv_coord_t)(cy - r), (lv_coord_t)(cx + r - 1), (lv_coord_t)(cy + r - 1)};
    return box(parent, a, color, LV_RADIUS_CIRCLE);
}

static lv_obj_t *text(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_style_text_font(l, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(l, lv_color_hex(color), LV_PART_MAIN);
    lv_label_set_text(l, "");
    return l;
}

// Texto centralizado numa coluna de largura fixa.
static lv_obj_t *centered(lv_obj_t *parent, lv_coord_t midX, lv_coord_t y, lv_coord_t width,
                          const lv_font_t *font, uint32_t color)
{
    lv_obj_t *l = text(parent, midX - width / 2, y, font, color);
    lv_obj_set_width(l, width);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    return l;
}

// "Sem album", "Sem artista" (valores padrao do TrackList) ou vazio.
static bool isPlaceholder(const char *s)
{
    return s == nullptr || s[0] == '\0' || strncmp(s, "Sem ", 4) == 0;
}

// -----------------------------------------------------------------------------
//  Montagem
// -----------------------------------------------------------------------------

void Cassette::create(lv_obj_t *scr)
{
    parent = scr;
    variantNumber = KIMUSIC_UI_VARIANT == 2 ? 2 : 1;
    lv_obj_set_style_bg_color(scr, lv_color_hex(COLOR_BG), LV_PART_MAIN);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    memset(&thumbImage, 0, sizeof(thumbImage));
    thumbImage.header.cf = LV_IMG_CF_TRUE_COLOR;
    thumbImage.header.w = THUMB;
    thumbImage.header.h = THUMB;
    thumbImage.data_size = sizeof(thumbPixels);
    thumbImage.data = reinterpret_cast<const uint8_t *>(thumbPixels);

    build();
}

void Cassette::toggleVariant()
{
    lv_obj_del(root);
    lv_obj_del(volumePanel);
    variantNumber = variantNumber == 1 ? 2 : 1;
    build();
}

void Cassette::build()
{
    scaledLayout = scaleLayout(LAYOUTS[variantNumber - 1]);
    L = &scaledLayout;
    lastRadiusLeft = -1;
    volumeVisible = false;

    root = lv_obj_create(parent);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    // ---- Corpo da fita ----
    lv_obj_t *shell = box(root, L->shell, COLOR_SHELL, sy(12));
    lv_obj_set_style_border_color(shell, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
    lv_obj_set_style_border_width(shell, 2, LV_PART_MAIN);

    // Parafusos nos cantos.
    const lv_coord_t insetX = sx(8), insetY = sy(8), screw = sy(3);
    circle(root, L->shell.x1 + insetX, L->shell.y1 + insetY, screw, COLOR_SCREW);
    circle(root, L->shell.x2 - insetX, L->shell.y1 + insetY, screw, COLOR_SCREW);
    circle(root, L->shell.x1 + insetX, L->shell.y2 - insetY, screw, COLOR_SCREW);
    circle(root, L->shell.x2 - insetX, L->shell.y2 - insetY, screw, COLOR_SCREW);

    // ---- Etiqueta ----
    box(root, L->sticker, COLOR_STICKER, sy(6));
    if (L->fullTape) {
        // A: duas faixas (laranja + vermelha) acima do canto arredondado e a letra do lado.
        lv_area_t stripe = {L->sticker.x1, (lv_coord_t)(L->sticker.y2 - sy(12)), L->sticker.x2, (lv_coord_t)(L->sticker.y2 - sy(8))};
        box(root, stripe, COLOR_ACCENT, 0);
        stripe.y1 = stripe.y2 + 1;
        stripe.y2 = stripe.y1 + sy(1);
        box(root, stripe, COLOR_ACCENT_2, 0);
        lv_obj_t *side = text(root, L->sticker.x2 - sx(16), L->sticker.y2 - sy(32), Ui::MEDIUM, COLOR_ACCENT);
        lv_label_set_text(side, "A");

        // Cabecote: trapezio com os furos.
        const lv_coord_t headTop = sy(205), headBottom = L->shell.y2 - 1;
        headPoints[0] = {sx(62), headBottom};
        headPoints[1] = {sx(80), headTop};
        headPoints[2] = {sx(239), headTop};
        headPoints[3] = {sx(257), headBottom};
        headPoints[4] = {sx(62), headBottom};
        lv_obj_t *head = lv_line_create(root);
        lv_line_set_points(head, headPoints, 5);
        lv_obj_set_style_line_width(head, 2, LV_PART_MAIN);
        lv_obj_set_style_line_color(head, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
        circle(root, sx(110), sy(222), sy(5), COLOR_BG);
        circle(root, sx(209), sy(222), sy(5), COLOR_BG);
        box(root, scaleArea({141, 218, 146, 226}), COLOR_BG, 1);
        box(root, scaleArea({173, 218, 178, 226}), COLOR_BG, 1);
    } else {
        lv_area_t stripe = L->sticker;
        stripe.y1 = stripe.y2 - sy(5);
        box(root, stripe, COLOR_ACCENT, 0);
        lv_obj_t *brand = text(root, L->sticker.x1 + sx(8), L->sticker.y1 + sy(2), Ui::SMALL, COLOR_INK);
        lv_label_set_text(brand, "KiMusic  C-90");
    }

    // ---- Janela e carreteis ----
    lv_obj_t *window = box(root, L->window, COLOR_WINDOW, sy(10));
    lv_obj_set_style_border_color(window, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
    lv_obj_set_style_border_width(window, 1, LV_PART_MAIN);
    tapeMin = L->tapeMin;
    tapeMax = L->tapeMax;
    spokeLen = L->hubR - 2;
    createReel(left, L->reelLeftX, L->reelY, L->hubR);
    createReel(right, L->reelRightX, L->reelY, L->hubR);

    // Tempo no meio da janela: decorrido em cima, porcentagem embaixo.
    const lv_coord_t midX = (L->window.x1 + L->window.x2) / 2;
    const lv_coord_t winH = L->window.y2 - L->window.y1 + 1;
    const lv_coord_t y0 = L->window.y1 + (winH - sy(36)) / 2;
    timeLabel = centered(root, midX, y0, sx(60), Ui::MEDIUM, 0xFFFFFF);
    percentLabel = centered(root, midX, y0 + sy(20), sx(60), Ui::SMALL, COLOR_ACCENT);

    // ---- Capa e textos ----
    const uint32_t ink = L->fullTape ? COLOR_INK : 0xFFFFFF;
    const uint32_t inkDim = L->fullTape ? COLOR_INK_DIM : 0xB0B0B0;

    // Moldura 1 px maior que a capa: faz um contorno escuro em volta.
    lv_area_t frame = {(lv_coord_t)(L->thumb.x - 1), (lv_coord_t)(L->thumb.y - 1),
                       (lv_coord_t)(L->thumb.x + THUMB), (lv_coord_t)(L->thumb.y + THUMB)};
    box(root, frame, 0x3A3A3E, sy(5));
    thumbPlaceholder = lv_label_create(root);
    lv_label_set_text(thumbPlaceholder, LV_SYMBOL_AUDIO);
    lv_obj_set_style_text_font(thumbPlaceholder, Ui::LARGE, LV_PART_MAIN);
    lv_obj_set_style_text_color(thumbPlaceholder, lv_color_hex(COLOR_TEXT_DIM), LV_PART_MAIN);
    lv_obj_set_pos(thumbPlaceholder, L->thumb.x + THUMB / 2 - sy(8), L->thumb.y + THUMB / 2 - sy(10));

    thumb = lv_img_create(root);
    lv_img_set_src(thumb, &thumbImage);
    lv_obj_set_pos(thumb, L->thumb.x, L->thumb.y);
    lv_obj_set_style_radius(thumb, sy(4), LV_PART_MAIN);
    lv_obj_set_style_clip_corner(thumb, true, LV_PART_MAIN);
    lv_obj_add_flag(thumb, LV_OBJ_FLAG_HIDDEN);

    title = text(root, L->text.x, L->text.y, Ui::MEDIUM, ink);
    lv_obj_set_width(title, L->textWidth);
    lv_obj_set_height(title, lv_font_get_line_height(Ui::MEDIUM));   // rola so uma linha
    lv_label_set_long_mode(title, LV_LABEL_LONG_SCROLL);                        // vai e volta
    lv_obj_set_style_anim_speed(title, 18, LV_PART_MAIN);                       // px/s: leitura calma
    artist = text(root, L->text.x, L->text.y + sy(24), Ui::SMALL, ink);
    album = text(root, L->text.x, L->text.y + sy(44), Ui::SMALL, inkDim);
    lv_obj_set_width(artist, L->textWidth);
    lv_obj_set_width(album, L->fullTape ? L->textWidth - sx(22) : L->textWidth);   // A: nao encosta no "A"
    lv_label_set_long_mode(artist, LV_LABEL_LONG_DOT);
    lv_label_set_long_mode(album, LV_LABEL_LONG_DOT);

    progressBar = nullptr;
    if (!L->fullTape) {
        progressBar = lv_bar_create(root);
        lv_obj_set_pos(progressBar, L->text.x, L->text.y + sy(76));
        lv_obj_set_size(progressBar, L->textWidth, sy(6));
        lv_obj_set_style_bg_color(progressBar, lv_color_hex(0x3A3A40), LV_PART_MAIN);
        lv_obj_set_style_bg_color(progressBar, lv_color_hex(COLOR_ACCENT), LV_PART_INDICATOR);
    }

    // ---- Barra de estado ----
    playIcon = text(root, sx(8), sy(3), Ui::SMALL, 0xFFFFFF);
    modesLabel = text(root, sx(30), sy(3), Ui::SMALL, COLOR_TEXT_DIM);
    controlsLabel = text(root, sx(92), sy(3), Ui::SMALL, COLOR_ACCENT);
    batteryLabel = lv_label_create(root);
    lv_obj_set_style_text_font(batteryLabel, Ui::SMALL, LV_PART_MAIN);
    lv_obj_set_style_text_color(batteryLabel, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(batteryLabel, LV_ALIGN_TOP_RIGHT, -sx(8), sy(3));
    lv_label_set_text(batteryLabel, "");

    // ---- Volume: painel por cima da fita (abaixo do menu e dos avisos) ----
    volumePanel = lv_obj_create(lv_layer_top());
    lv_obj_move_background(volumePanel);
    lv_obj_remove_style_all(volumePanel);
    lv_obj_set_size(volumePanel, sx(220), sy(30));
    lv_obj_align(volumePanel, LV_ALIGN_BOTTOM_MID, 0, -sy(10));
    lv_obj_set_style_bg_color(volumePanel, lv_color_hex(0x1C1C20), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(volumePanel, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_style_radius(volumePanel, sy(15), LV_PART_MAIN);
    lv_obj_set_style_border_color(volumePanel, lv_color_hex(COLOR_EDGE), LV_PART_MAIN);
    lv_obj_set_style_border_width(volumePanel, 1, LV_PART_MAIN);
    lv_obj_clear_flag(volumePanel, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *icon = lv_label_create(volumePanel);
    lv_label_set_text(icon, LV_SYMBOL_VOLUME_MAX);
    lv_obj_set_style_text_font(icon, Ui::SMALL, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_white(), LV_PART_MAIN);
    lv_obj_align(icon, LV_ALIGN_LEFT_MID, sx(12), 0);

    volumeBar = lv_bar_create(volumePanel);
    lv_obj_set_size(volumeBar, sx(130), sy(6));
    lv_obj_align(volumeBar, LV_ALIGN_LEFT_MID, sx(40), 0);
    lv_bar_set_range(volumeBar, 0, 100);
    lv_obj_set_style_bg_color(volumeBar, lv_color_hex(0x3A3A40), LV_PART_MAIN);
    lv_obj_set_style_bg_color(volumeBar, lv_color_hex(COLOR_ACCENT), LV_PART_INDICATOR);

    volumeValue = lv_label_create(volumePanel);
    lv_obj_set_style_text_font(volumeValue, Ui::SMALL, LV_PART_MAIN);
    lv_obj_set_style_text_color(volumeValue, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_width(volumeValue, sx(30));
    lv_obj_set_style_text_align(volumeValue, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
    lv_obj_align(volumeValue, LV_ALIGN_RIGHT_MID, -sx(12), 0);
    lv_label_set_text(volumeValue, "");
    lv_obj_add_flag(volumePanel, LV_OBJ_FLAG_HIDDEN);

    // Repoe o ultimo estado (na 1a vez sao os valores iniciais).
    std::string t = infoTitle, a = infoArtist, al = infoAlbum;
    setMusicInfo(t.c_str(), a.c_str(), al.c_str());
    setProgress(elapsedSec, durationSec);
    setPlaying(playing);
    setVolume(volumeValueNow, 0);
    setBattery(batteryPercent, batteryCharging);
    setModes(shuffleMode, repeatMode);
    setControls(controlsLocked);
    showThumb(thumbShown);
}

void Cassette::createReel(Reel &reel, lv_coord_t cx, lv_coord_t cy, lv_coord_t hubR)
{
    reel.cx = cx;
    reel.cy = cy;
    reel.tape = circle(root, cx, cy, tapeMax, COLOR_TAPE);
    lv_obj_set_style_border_color(reel.tape, lv_color_hex(COLOR_TAPE_RIM), LV_PART_MAIN);
    lv_obj_set_style_border_width(reel.tape, 1, LV_PART_MAIN);
    reel.hub = circle(root, cx, cy, hubR, COLOR_HUB);
    for (int i = 0; i < 3; i++) {
        lv_obj_t *line = lv_line_create(root);
        lv_obj_set_style_line_width(line, sy(3), LV_PART_MAIN);
        lv_obj_set_style_line_color(line, lv_color_hex(COLOR_SPOKE), LV_PART_MAIN);
        lv_obj_set_style_line_rounded(line, true, LV_PART_MAIN);
        // Linha posicionada no canto do quadrado do miolo: so essa area e redesenhada.
        lv_obj_set_pos(line, cx - spokeLen, cy - spokeLen);
        reel.spokes[i] = line;
    }
    drawSpokes(reel, angle);
}

void Cassette::drawSpokes(Reel &reel, int degrees)
{
    const lv_coord_t spokeIn = sy(3);   // raio comeca fora do furo do miolo
    for (int i = 0; i < 3; i++) {
        float a = (degrees + i * 120) * 3.14159265f / 180.0f;
        float c = cosf(a), s = sinf(a);
        reel.points[i][0].x = spokeLen + (lv_coord_t)lroundf(spokeIn * c);
        reel.points[i][0].y = spokeLen + (lv_coord_t)lroundf(spokeIn * s);
        reel.points[i][1].x = spokeLen + (lv_coord_t)lroundf(spokeLen * c);
        reel.points[i][1].y = spokeLen + (lv_coord_t)lroundf(spokeLen * s);
        lv_line_set_points(reel.spokes[i], reel.points[i], 2);
    }
}

void Cassette::placeTape(Reel &reel, lv_coord_t r)
{
    lv_obj_set_size(reel.tape, 2 * r, 2 * r);
    lv_obj_set_pos(reel.tape, reel.cx - r, reel.cy - r);
}

// -----------------------------------------------------------------------------
//  Atualizacoes
// -----------------------------------------------------------------------------

void Cassette::tick(uint32_t now)
{
    if (playing && awake && now - lastFrame >= 100) {   // ~10 quadros/s
        lastFrame = now;
        angle = (angle + 20) % 120;   // 3 raios: a cada 120 graus o desenho se repete
        drawSpokes(left, angle);
        drawSpokes(right, angle);
    }
    // Em pausa, o tempo decorrido pisca (como nos aparelhos antigos).
    if (!playing && awake && now - lastBlink >= 500) {
        lastBlink = now;
        setTimeDim(!blinkDim);
    }
    // Bateria fraca: o icone (ja vermelho) pisca.
    bool low = batteryPercent >= 0 && batteryPercent <= Config::BATTERY_LOW_PERCENT && !batteryCharging;
    if (low && awake && now - lastBatteryBlink >= 500) {
        lastBatteryBlink = now;
        bool dim = lv_obj_get_style_text_opa(batteryLabel, LV_PART_MAIN) == LV_OPA_COVER;
        lv_obj_set_style_text_opa(batteryLabel, dim ? LV_OPA_20 : LV_OPA_COVER, LV_PART_MAIN);
    }
    if (volumeVisible && now - volumeShownAt >= 1000) {
        volumeVisible = false;
        lv_obj_add_flag(volumePanel, LV_OBJ_FLAG_HIDDEN);
    }
}

void Cassette::setTimeDim(bool dim)
{
    blinkDim = dim;
    lv_obj_set_style_text_opa(timeLabel, dim ? LV_OPA_30 : LV_OPA_COVER, LV_PART_MAIN);
}

void Cassette::setMusicInfo(const char *t, const char *a, const char *al)
{
    infoTitle = t;
    infoArtist = a;
    infoAlbum = al;

    char clean[128];
    TitleText::clean(t, clean, sizeof(clean));
    TitleText::stripArtistPrefix(clean, a);
    lv_label_set_text(title, clean);

    // Sem artista: texto apagado. Sem album: linha escondida (fica mais limpo).
    lv_label_set_text(artist, a);
    lv_obj_set_style_text_opa(artist, isPlaceholder(a) ? LV_OPA_50 : LV_OPA_COVER, LV_PART_MAIN);
    lv_label_set_text(album, al);
    bool noAlbum = isPlaceholder(al);
    if (noAlbum) {
        lv_obj_add_flag(album, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_clear_flag(album, LV_OBJ_FLAG_HIDDEN);
    }

    // A sem album: titulo + artista centralizados na altura da capa.
    lv_coord_t top = L->text.y;
    if (L->fullTape && noAlbum) {
        lv_coord_t blockH = sy(24) + lv_font_get_line_height(Ui::SMALL);
        top = L->thumb.y + (THUMB - blockH) / 2;
    }
    lv_obj_set_y(title, top);
    lv_obj_set_y(artist, top + sy(24));
}

void Cassette::setProgress(uint32_t elapsed, uint32_t duration)
{
    if (duration == 0) duration = 1;
    if (elapsed > duration) elapsed = duration;
    elapsedSec = elapsed;
    durationSec = duration;
    float frac = (float)elapsed / duration;

    // Area da fita conservada: r^2 = rmin^2 + (rmax^2 - rmin^2) * fracao.
    float span = (float)tapeMax * tapeMax - (float)tapeMin * tapeMin;
    int rLeft = (int)lroundf(sqrtf(tapeMin * tapeMin + span * (1 - frac)));
    int rRight = (int)lroundf(sqrtf(tapeMin * tapeMin + span * frac));
    if (rLeft != lastRadiusLeft) {
        lastRadiusLeft = rLeft;
        placeTape(left, rLeft);
        placeTape(right, rRight);
    }

    char buf[16];
    snprintf(buf, sizeof(buf), "%lu:%02lu", (unsigned long)(elapsed / 60), (unsigned long)(elapsed % 60));
    lv_label_set_text(timeLabel, buf);
    snprintf(buf, sizeof(buf), "%u%%", (unsigned)(elapsed * 100 / duration));
    lv_label_set_text(percentLabel, buf);

    if (progressBar) {
        lv_bar_set_range(progressBar, 0, (int32_t)duration);
        lv_bar_set_value(progressBar, (int32_t)elapsed, LV_ANIM_OFF);
    }
}

void Cassette::setPlaying(bool p)
{
    playing = p;
    lv_label_set_text(playIcon, p ? LV_SYMBOL_PLAY : LV_SYMBOL_PAUSE);
    if (p) {
        setTimeDim(false);   // tocando: tempo sempre aceso
    }
}

void Cassette::setVolume(int volume, uint32_t now)
{
    volumeValueNow = volume;
    lv_bar_set_value(volumeBar, volume, LV_ANIM_OFF);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", volume);
    lv_label_set_text(volumeValue, buf);
    if (now == 0) {
        return;   // valor inicial (ao ligar): nao mostra o painel
    }
    lv_obj_clear_flag(volumePanel, LV_OBJ_FLAG_HIDDEN);
    volumeVisible = true;
    volumeShownAt = now;
}

void Cassette::setBattery(int percent, bool charging)
{
    batteryPercent = percent;
    batteryCharging = charging;
    lv_obj_set_style_text_opa(batteryLabel, LV_OPA_COVER, LV_PART_MAIN);   // tick() pisca se fraca
    const char *bolt = charging ? LV_SYMBOL_CHARGE " " : "";
    if (percent < 0) {
        lv_label_set_text(batteryLabel, bolt);
        lv_obj_set_style_text_color(batteryLabel, lv_color_white(), LV_PART_MAIN);
        return;
    }
    const char *icon = percent > 80 ? LV_SYMBOL_BATTERY_FULL :
                       percent > 55 ? LV_SYMBOL_BATTERY_3 :
                       percent > 30 ? LV_SYMBOL_BATTERY_2 :
                       percent > 10 ? LV_SYMBOL_BATTERY_1 : LV_SYMBOL_BATTERY_EMPTY;
    char buf[32];
    snprintf(buf, sizeof(buf), "%s%d%% %s", bolt, percent, icon);
    lv_label_set_text(batteryLabel, buf);
    bool low = percent <= Config::BATTERY_LOW_PERCENT && !charging;
    lv_obj_set_style_text_color(batteryLabel, low ? lv_color_hex(COLOR_ACCENT_2) : lv_color_white(), LV_PART_MAIN);
}

void Cassette::setModes(ShuffleMode shuffle, RepeatMode repeat)
{
    shuffleMode = shuffle;
    repeatMode = repeat;
    char buf[24] = "";
    if (shuffle != ShuffleMode::Off) strcat(buf, LV_SYMBOL_SHUFFLE "  ");
    if (repeat == RepeatMode::All) strcat(buf, LV_SYMBOL_LOOP);
    if (repeat == RepeatMode::One) strcat(buf, LV_SYMBOL_LOOP "1");
    lv_label_set_text(modesLabel, buf);
}

void Cassette::setControls(bool locked)
{
    controlsLocked = locked;
    lv_label_set_text(controlsLabel, locked ? SYMBOL_LOCK " HOLD" : "");
}

void Cassette::showThumb(bool visible)
{
    thumbShown = visible;
    if (visible) {
        lv_img_cache_invalidate_src(&thumbImage);   // o conteudo do buffer mudou
        lv_obj_clear_flag(thumb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(thumbPlaceholder, LV_OBJ_FLAG_HIDDEN);
        lv_obj_invalidate(thumb);
    } else {
        lv_obj_add_flag(thumb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(thumbPlaceholder, LV_OBJ_FLAG_HIDDEN);
    }
}
