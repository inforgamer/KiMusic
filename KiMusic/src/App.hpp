// =============================================================================
//  App.hpp  -  Le os controles e entrega ao InputRouter
// -----------------------------------------------------------------------------
//  So hardware: coroa (encoder por interrupcao), 4 botoes, Energia e FN
//  (deslizantes) e o LED. O que cada controle faz fica no core/InputRouter (testado no PC).
//
//  Os botoes sao lidos numa tarefa a cada 5 ms (nao no loop): o loop pode demorar
//  redesenhando a tela sem perder um toque rapido. Cada evento guarda o instante
//  em que aconteceu. FN e coroa tambem mandam Down/Up (trava; coroa como modificador).
//
//  LED (faixa da Energia): aceso = ligado, fraco = travado, pisca = bateria fraca.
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
        bool poll(uint32_t nowMs);     // chamar no loop; true se algum botao/coroa mexeu
        void discardInput();           // esquece os toques ainda nao tratados
        void updateLed(uint32_t nowMs, bool batteryLow);

    private:
        static constexpr int QUEUE_SIZE = 16;
        static constexpr uint32_t BLINK_MS = 500;   // bateria fraca: aceso/apagado
        static constexpr uint8_t LED_ON = 255, LED_DIM = 20;   // PWM 0..255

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
        bool wheelWasDown = false;
        bool ignorePower = false;   // Energia ainda apertada desde o boot: ignora ate soltar

        // Fila preenchida pela tarefa de leitura; o loop esvazia (protegida por inputLock).
        InputEvent queue[QUEUE_SIZE];
        int queued = 0;
        portMUX_TYPE inputLock = portMUX_INITIALIZER_UNLOCKED;
        static void inputTask(void *self);
        void sampleButtons();
        void push(Control control, ButtonEvent event, uint32_t now);
        void pushKind(Control control, InputKind kind, uint32_t now);

};

#endif
