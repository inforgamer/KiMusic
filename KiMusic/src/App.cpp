// =============================================================================
//  App.cpp  -  Implementacao (ver App.hpp)
// =============================================================================
#include "App.hpp"
#include "Config.hpp"

#include <Arduino.h>

App::App(Player &p, InputRouter &r)
    : player(p),
      router(r),
      wheel(Config::PIN_WHEEL_A, Config::PIN_WHEEL_B),
      wheelClick(Config::PIN_WHEEL_CLICK, Config::WHEEL_HOLD_MS),
      previousButton(Config::PIN_PREVIOUS, Config::SEEK_HOLD_MS, Config::SEEK_REPEAT_MS),
      playButton(Config::PIN_PLAY),
      nextButton(Config::PIN_NEXT, Config::SEEK_HOLD_MS, Config::SEEK_REPEAT_MS),
      powerButton(Config::PIN_POWER, Config::POWER_HOLD_MS),
      fnButton(Config::PIN_FN) {}

void App::begin()
{
    wheel.begin();
    wheelClick.begin();
    previousButton.begin();
    playButton.begin();
    nextButton.begin();
    powerButton.begin();
    fnButton.begin();
    ignorePower = digitalRead(Config::PIN_POWER) == LOW;   // ainda segurando o aperto que ligou
    pinMode(Config::PIN_FN_LED, OUTPUT);
    digitalWrite(Config::PIN_FN_LED, LOW);

    // Prioridade acima do loop (1): le os botoes no horario mesmo com a tela ocupada.
    xTaskCreatePinnedToCore(inputTask, "input", 3072, this, 2, nullptr, 1);
}

void App::inputTask(void *self)
{
    for (;;) {
        static_cast<App *>(self)->sampleButtons();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void App::pushKind(Control control, InputKind kind, uint32_t now)
{
    portENTER_CRITICAL(&inputLock);
    if (queued < QUEUE_SIZE) {   // cheia (loop travado): o toque se perde, mas nada quebra
        queue[queued++] = {control, kind, now};
    }
    portEXIT_CRITICAL(&inputLock);
}

void App::push(Control control, ButtonEvent event, uint32_t now)
{
    switch (event) {
        case ButtonEvent::Click:       pushKind(control, InputKind::Click, now);       break;
        case ButtonEvent::LongPress:   pushKind(control, InputKind::Hold, now);        break;
        case ButtonEvent::Repeat:      pushKind(control, InputKind::Repeat, now);      break;
        case ButtonEvent::LongRelease: pushKind(control, InputKind::HoldRelease, now); break;
        case ButtonEvent::None:                                                        break;
    }
}

void App::sampleButtons()
{
    uint32_t now = millis();
    // FN primeiro: um FN + Play apertados juntos chegam na ordem certa.
    fnButton.poll();
    bool fn = fnButton.isPressed();
    if (fn != fnWasDown) {
        fnWasDown = fn;
        pushKind(Control::Fn, fn ? InputKind::Down : InputKind::Up, now);
    }
    push(Control::Wheel,    wheelClick.poll(),     now);
    push(Control::Previous, previousButton.poll(), now);
    push(Control::Play,     playButton.poll(),     now);
    push(Control::Next,     nextButton.poll(),     now);
    ButtonEvent power = powerButton.poll();
    if (!ignorePower) {
        push(Control::Power, power, now);
    } else if (power == ButtonEvent::Click || power == ButtonEvent::LongRelease) {
        ignorePower = false;   // soltou: o proximo aperto ja vale
    }
}

void App::discardInput()
{
    portENTER_CRITICAL(&inputLock);
    queued = 0;
    portEXIT_CRITICAL(&inputLock);
    wheel.readRotate();
}

bool App::poll(uint32_t nowMs)
{
    InputEvent events[QUEUE_SIZE];
    portENTER_CRITICAL(&inputLock);
    int count = queued;
    for (int i = 0; i < count; i++) events[i] = queue[i];
    queued = 0;
    portEXIT_CRITICAL(&inputLock);

    for (int i = 0; i < count; i++) {
        router.handle(events[i]);
    }
    int steps = wheel.readRotate();
    router.rotate(steps, nowMs);
    router.update(nowMs);
    player.update(nowMs);   // a musica continua andando com o menu aberto ou a tela apagada
    updateLed(nowMs);
    return count > 0 || steps != 0;
}

void App::updateLed(uint32_t now)
{
    if (router.takeLedBlink()) {
        blinkStart = now | 1;   // nunca 0
    }
    bool on = router.touchEnabled();
    if (blinkStart) {
        uint32_t t = now - blinkStart;
        if (t >= 4 * BLINK_MS) {
            blinkStart = 0;
        } else {
            on = (t / BLINK_MS) % 2 == 0;   // aceso, apagado, aceso, apagado
        }
    }
    digitalWrite(Config::PIN_FN_LED, on ? HIGH : LOW);
}
