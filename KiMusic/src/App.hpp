// =============================================================================
//  App.hpp  -  Le os controles e entrega ao InputRouter
// -----------------------------------------------------------------------------
//  So hardware: roda (encoder por interrupcao), 5 botoes e o LED do FN. O que
//  cada controle faz fica no core/InputRouter (testado no PC).
//
//  Os botoes sao lidos numa tarefa a cada 5 ms (nao no loop): o loop pode demorar
//  redesenhando a tela sem perder um toque rapido. Cada evento guarda o instante
//  em que aconteceu (o FN mede quanto tempo ficou apertado).
//
//  LED do FN: aceso = toque ligado; pisca 2x rapido para confirmar uma combinacao.
// =============================================================================
#ifndef APP_HPP
#define APP_HPP

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "core/Player.hpp"
#include "core/InputRouter.hpp"
#include "input/Encoder.hpp"
#include "input/Button.hpp"

class App
{
    public:
        App(Player &player, InputRouter &router);

        void begin();                  // configura os pinos e inicia a leitura dos botoes
        bool poll(uint32_t nowMs);     // chamar no loop; true se algum botao/roda mexeu
        void discardInput();           // esquece os toques ainda nao tratados

    private:
        static constexpr int QUEUE_SIZE = 16;
        static constexpr uint32_t BLINK_MS = 100;   // cada metade da piscada

        Player &player;
        InputRouter &router;

        Encoder wheel;
        Button wheelClick;
        Button previousButton;
        Button playButton;
        Button nextButton;
        Button powerButton;
        Button fnButton;
        bool fnWasDown = false;
        bool ignorePower = false;   // Energia ainda apertada desde o boot: ignora ate soltar

        // Fila preenchida pela tarefa de leitura; o loop esvazia (protegida por inputLock).
        InputEvent queue[QUEUE_SIZE];
        int queued = 0;
        portMUX_TYPE inputLock = portMUX_INITIALIZER_UNLOCKED;
        static void inputTask(void *self);
        void sampleButtons();
        void push(Control control, ButtonEvent event, uint32_t now);
        void pushKind(Control control, InputKind kind, uint32_t now);

        uint32_t blinkStart = 0;   // 0 = sem piscada
        void updateLed(uint32_t now);
};

#endif
