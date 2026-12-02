// =============================================================================
//  view/Cassette.hpp  -  Tela de musica em forma de fita cassete (LVGL puro)
// -----------------------------------------------------------------------------
//  Duas variantes (KIMUSIC_UI_VARIANT em Config.hpp escolhe a inicial; o botao
//  BOOT troca com o aparelho ligado, ver main.cpp):
//    1 = A: a fita ocupa a tela toda; etiqueta com capa, titulo, artista e album
//    2 = B: a fita ocupa a metade de cima; capa e textos numa faixa embaixo
//
//  Pecas:
//    - etiqueta ............. titulo (vai e volta devagar se for longo), artista,
//                             album, capa THUMB com cantos arredondados, letra "A"
//                             e duas faixas de cor. Sem album, o texto centraliza (A)
//    - titulo limpo ......... sem "[Music Video]" e sem o artista repetido
//                             (lib/media/TitleText, testado no PC)
//    - carreteis ............ giram so tocando (3 raios, 20 graus a cada 100 ms)
//    - fita enrolada ........ o carretel da esquerda esvazia e o da direita enche
//    - janela ............... tempo decorrido e porcentagem; em pausa o tempo pisca
//    - cabecote (A) ......... trapezio com os furos, como numa fita de verdade
//    - barra de estado ...... Play/Pause, Aleatorio, Repetir, cadeado (FN travada),
//                             bateria (vermelha piscando se fraca; raio carregando)
//    - volume ............... painel com icone, barra e numero; some 1 s depois
//
//  Construida em codigo (nao no SquareLine): o SquareLine nao faz animacao propria.
// =============================================================================
#ifndef VIEW_CASSETTE_HPP
#define VIEW_CASSETTE_HPP

#include <lvgl.h>
#include <stdint.h>
#include <string>

#include "core/Types.hpp"

struct CassetteLayout;

class Cassette
{
    public:
#ifdef KIMUSIC_TELA_35
        static constexpr int THUMB = 94;   // lado da capa na etiqueta (metade da capa decodificada)
#else
        static constexpr int THUMB = 70;
#endif

        void create(lv_obj_t *parent);     // monta a tela (chamar uma vez)
        void tick(uint32_t nowMs);         // anima carreteis, pisca o tempo em pausa, esconde o volume

        // Troca A <-> B na hora (refaz a tela e repoe musica, tempo, capa e estado).
        void toggleVariant();
        int variant() const { return variantNumber; }

        void setMusicInfo(const char *title, const char *artist, const char *album);   // ja convertidos
        void setProgress(uint32_t elapsed, uint32_t duration);
        void setPlaying(bool playing);
        void setVolume(int volume, uint32_t nowMs);
        void setBattery(int percent, bool charging);   // -1 = sem medidor (so o raio, se carregando)
        void setModes(ShuffleMode shuffle, RepeatMode repeat);
        void setControls(bool locked);
        void setAwake(bool on) { awake = on; }   // tela apagada: para a animacao

        // Capa: thumbnail THUMB x THUMB (RGB565, bytes ja trocados para o LVGL).
        lv_color_t *thumbBuffer() { return thumbPixels; }
        void showThumb(bool visible);

    private:
        struct Reel
        {
            lv_obj_t *tape = nullptr;          // fita enrolada (circulo)
            lv_obj_t *hub = nullptr;           // miolo
            lv_obj_t *spokes[3] = {};          // raios
            lv_point_t points[3][2];
            lv_coord_t cx = 0, cy = 0;         // centro
        };

        int variantNumber = 1;                 // create() comeca em KIMUSIC_UI_VARIANT
        const CassetteLayout *L = nullptr;
        lv_obj_t *parent = nullptr;
        lv_obj_t *root = nullptr;              // tudo da fita (menos o volume) fica aqui dentro

        Reel left, right;
        lv_coord_t tapeMin = 0, tapeMax = 0;   // raio da fita vazia / cheia
        lv_coord_t spokeLen = 0;

        lv_obj_t *title = nullptr;
        lv_obj_t *artist = nullptr;
        lv_obj_t *album = nullptr;
        lv_obj_t *thumb = nullptr;
        lv_obj_t *thumbPlaceholder = nullptr;
        lv_obj_t *timeLabel = nullptr;         // decorrido
        lv_obj_t *percentLabel = nullptr;
        lv_obj_t *progressBar = nullptr;       // so na variante B
        lv_obj_t *playIcon = nullptr;
        lv_obj_t *modesLabel = nullptr;
        lv_obj_t *controlsLabel = nullptr;
        lv_obj_t *batteryLabel = nullptr;
        lv_obj_t *volumePanel = nullptr;
        lv_obj_t *volumeBar = nullptr;
        lv_obj_t *volumeValue = nullptr;

        lv_point_t headPoints[5];              // contorno do cabecote (o lv_line guarda o ponteiro)

        lv_img_dsc_t thumbImage;
        lv_color_t thumbPixels[THUMB * THUMB];

        // Ultimo estado recebido: repintado quando a variante troca.
        std::string infoTitle, infoArtist, infoAlbum;
        uint32_t elapsedSec = 0, durationSec = 1;
        int volumeValueNow = 0;
        int batteryPercent = -1;
        bool batteryCharging = false;
        uint32_t lastBatteryBlink = 0;
        ShuffleMode shuffleMode = ShuffleMode::Off;
        RepeatMode repeatMode = RepeatMode::Off;
        bool controlsLocked = false;
        bool thumbShown = false;

        bool playing = false;
        bool awake = true;
        int angle = 0;                         // graus dos raios
        uint32_t lastFrame = 0;
        uint32_t lastBlink = 0;
        bool blinkDim = false;
        uint32_t volumeShownAt = 0;
        bool volumeVisible = false;
        int lastRadiusLeft = -1;

        void build();
        void createReel(Reel &reel, lv_coord_t cx, lv_coord_t cy, lv_coord_t hubR);
        void placeTape(Reel &reel, lv_coord_t r);
        void drawSpokes(Reel &reel, int degrees);
        void setTimeDim(bool dim);
};

#endif
