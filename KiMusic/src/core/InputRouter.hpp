// =============================================================================
//  core/InputRouter.hpp  -  Decide o que cada controle faz (layout Walkman)
// -----------------------------------------------------------------------------
//  Recebe eventos ja limpos (debounce feito no input/) e chama Player, Menu e
//  Device. Sem Arduino: testado no PC (test/host/core_test.cpp).
//
//  Tela de musica:
//    girar a roda ............ volume (+FN: brilho +-5%, gravado ao soltar o FN)
//    clique da roda .......... abre o menu        (segurar 1 s: lista de musicas)
//    Anterior / Proxima ...... troca de faixa     (segurar: -/+5 s a cada 300 ms)
//    Play/Pause .............. toca/pausa
//    Energia ................. toque: apaga/acende a tela; segurar 2 s e soltar: desliga
//    FN sozinho (< 500 ms) ... liga o toque por 10 s (LED aceso)
//    FN segurado 3 s ......... trava/destrava os controles (so Energia e FN funcionam)
//    FN + Play ............... Aleatorio liga/desliga
//    FN + Proxima ............ Repetir: Desligado -> Todas -> Uma
//    FN + Anterior ........... Favoritar a musica
//    FN + clique da roda ..... girar a interface (retrato) - ainda nao feito
//  Menu aberto: roda move, clique escolhe, Anterior volta, Play fecha.
//  Tela apagada: so acende (a roda e o Play continuam funcionando, como no Walkman).
//  Volume e Repetir sao gravados SAVE_DELAY_MS depois da ultima mudanca.
// =============================================================================
#ifndef CORE_INPUTROUTER_HPP
#define CORE_INPUTROUTER_HPP

#include <stdint.h>

#include "core/Player.hpp"
#include "core/Menu.hpp"
#include "core/DeviceControl.hpp"
#include "core/PlayerView.hpp"

enum class Control : uint8_t { Wheel, Previous, Play, Next, Power, Fn };

enum class InputKind : uint8_t
{
    Click,         // toque (nos botoes que podem ser segurados, chega ao soltar)
    Hold,          // completou o tempo de segurar
    Repeat,        // continua segurado (Anterior/Proxima)
    HoldRelease,   // soltou depois de Hold
    Down,          // FN: apertou
    Up             // FN: soltou
};

struct InputEvent
{
    Control control;
    InputKind kind;
    uint32_t timeMs;   // quando aconteceu (a tarefa de leitura roda mais rapido que o loop)
};

class InputRouter
{
    public:
        static constexpr uint32_t FN_TAP_MS = 500;       // FN mais curto que isso = liga o toque
        static constexpr uint32_t FN_LOCK_MS = 3000;     // FN segurado sozinho = trava
        static constexpr uint32_t TOUCH_MS = 10000;      // toque ligado pelo FN
        static constexpr uint32_t SAVE_DELAY_MS = 5000;  // grava volume/Repetir depois de parar
        static constexpr int BRIGHTNESS_STEP = 5;        // % por clique da roda com FN

        InputRouter(Player &player, Menu &menu, DeviceControl &device, PlayerView &view)
            : player(player), menu(menu), device(device), view(view) {}

        void handle(const InputEvent &e);
        void rotate(int steps, uint32_t now);   // passos da roda desde a ultima leitura
        void touched(uint32_t now);             // a tela foi tocada: o toque fica ligado mais tempo
        void update(uint32_t now);              // tempos (toque, trava, gravar ajustes)

        bool touchEnabled() const;              // LED do FN e leitura do toque
        bool isLocked() const { return locked; }
        bool takeLedBlink() { bool b = blink; blink = false; return b; }   // confirma combinacao

    private:
        Player &player;
        Menu &menu;
        DeviceControl &device;
        PlayerView &view;

        bool fnDown = false;
        uint32_t fnSince = 0;
        bool fnUsed = false;            // outro controle foi usado com o FN segurado
        bool fnLockDone = false;        // este aperto ja travou/destravou
        bool brightnessChanged = false; // gravar ao soltar o FN

        bool touchOn = false;
        uint32_t touchUntil = 0;
        bool locked = false;
        bool blink = false;

        bool settingsDirty = false;
        uint32_t dirtySince = 0;

        bool reportedLocked = false;
        bool reportedTouch = false;

        void handleFn(const InputEvent &e);
        void handleCombo(const InputEvent &e);
        void handleMenu(const InputEvent &e);
        void handlePlayer(const InputEvent &e);
        void markDirty(uint32_t now) { settingsDirty = true; dirtySince = now; }
        void report();   // avisa a view se travado/toque mudou
};

#endif
