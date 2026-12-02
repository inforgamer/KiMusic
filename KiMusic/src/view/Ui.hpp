// =============================================================================
//  view/Ui.hpp  -  Escala da interface para a tela de verdade
// -----------------------------------------------------------------------------
//  As medidas da interface foram desenhadas em 320x240 (tela 2,8"). Na tela real
//  (lv_disp_get_hor_res/ver_res) elas escalam: x e larguras pela largura; y,
//  alturas e raios pela altura (circulos continuam redondos). Em 320x240 nada muda.
//  Fontes: um degrau acima na tela de 3,5" (KIMUSIC_TELA_35).
// =============================================================================
#ifndef VIEW_UI_HPP
#define VIEW_UI_HPP

#include <lvgl.h>

namespace Ui
{
    inline lv_coord_t sx(int v) { return (lv_coord_t)(v * lv_disp_get_hor_res(nullptr) / 320); }
    inline lv_coord_t sy(int v) { return (lv_coord_t)(v * lv_disp_get_ver_res(nullptr) / 240); }

#ifdef KIMUSIC_TELA_35
    constexpr const lv_font_t *SMALL  = &lv_font_montserrat_18;
    constexpr const lv_font_t *MEDIUM = &lv_font_montserrat_22;
    constexpr const lv_font_t *LARGE  = &lv_font_montserrat_24;
#else
    constexpr const lv_font_t *SMALL  = &lv_font_montserrat_14;
    constexpr const lv_font_t *MEDIUM = &lv_font_montserrat_16;
    constexpr const lv_font_t *LARGE  = &lv_font_montserrat_18;
#endif
}

#endif
