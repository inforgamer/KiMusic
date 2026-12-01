// =============================================================================
//  core/InputRouter.hpp  -  Decide o que cada controle faz (layout Walkman)
// -----------------------------------------------------------------------------
//  Recebe eventos ja limpos (debounce feito no input/) e chama Player, Menu e
//  Device. Sem Arduino: testado no PC (test/host/core_test.cpp).
//
//  Tela de musica:
//    girar a coroa ............ volume
//    clique da coroa .......... abre o menu        (segurar 1 s e soltar: lista de musicas)
//    Anterior / Proxima ....... troca de faixa     (segurar: -/+5 s a cada 300 ms)
//    Play/Pause ............... toca/pausa
//    Energia (tecla) .......... toque: apaga/acende a tela; segurar 2 s e soltar: desliga
//                               (desligado: segurar 2 s liga; toque curto volta a dormir)
//    FN (deslizante com trava): ligada = controles travados (so Energia e FN funcionam);
//                               cadeado na barra de estado. Travado com a tela apagada,
//                               um botao acende a tela por LOCK_PEEK_MS com "Travado"
//    coroa segurada + Play .... Aleatorio liga/desliga
//    coroa segurada + Proxima . Repetir: Desligado -> Todas -> Uma
//    coroa segurada + Anterior  Favoritar a musica
//    coroa segurada + girar ... brilho +-5% (gravado ao soltar a coroa)
//  Coroa usada como modificador: ao soltar, nao abre o menu nem a lista.
//  Menu aberto: coroa move, clique escolhe, Anterior volta, Play fecha.
//  Tela apagada: so acende (a coroa e o Play continuam funcionando, como no Walkman).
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
    Down,          // FN ligada (trava) / coroa apertada
    Up             // FN desligada / coroa solta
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
        static constexpr uint32_t SAVE_DELAY_MS = 5000;  // grava volume/Repetir depois de parar
        static constexpr int BRIGHTNESS_STEP = 5;        // % por passo da coroa segurada
        static constexpr uint32_t LOCK_PEEK_MS = 1500;   // travado e tela apagada: cadeado aparece por

        InputRouter(Player &player, Menu &menu, DeviceControl &device, PlayerView &view)
            : player(player), menu(menu), device(device), view(view) {}

        void handle(const InputEvent &e);
        void rotate(int steps, uint32_t now);   // passos da coroa desde a ultima leitura
        void update(uint32_t now);              // grava ajustes depois de parar

        bool isLocked() const { return locked; }

    private:
        Player &player;
        Menu &menu;
        DeviceControl &device;
        PlayerView &view;

        bool wheelDown = false;
        bool wheelUsed = false;         // a coroa segurada foi modificador neste aperto
        bool brightnessChanged = false; // gravar ao soltar a coroa
        bool locked = false;            // FN ligada
        bool peeking = false;           // travado: tela acesa so para mostrar o cadeado
        uint32_t peekUntil = 0;

        bool settingsDirty = false;
        uint32_t dirtySince = 0;

        bool reportedLocked = false;

        void handleFn(const InputEvent &e);
        void handleWheelEdge(const InputEvent &e);
        bool comboActive() const { return wheelDown && !menu.isOpen() && !device.isScreenOff(); }
        void handleCombo(const InputEvent &e);
        void handleMenu(const InputEvent &e);
        void handlePlayer(const InputEvent &e);
        void markDirty(uint32_t now) { settingsDirty = true; dirtySince = now; }
        void report();   // avisa a view se travou/destravou
};

#endif
