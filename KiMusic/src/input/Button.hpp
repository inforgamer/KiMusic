// =============================================================================
//  input/Button.hpp  -  Botao com debounce, segurar e repetir
// -----------------------------------------------------------------------------
//  Botao ligado ao GND (usa INPUT_PULLUP). Debounce por tempo, sem delay().
//
//  Botao simples (holdMs = 0):
//      Click       -> no momento em que e apertado
//
//  Botao que pode ser segurado (holdMs > 0):
//      Click       -> ao soltar, se soltou antes de holdMs
//      LongPress   -> ao completar holdMs apertado
//      Repeat      -> a cada repeatMs depois do LongPress, enquanto segura (repeatMs > 0)
//      LongRelease -> ao soltar depois de um LongPress (nunca vem Click junto)
//  O Click vai para o soltar de proposito: so assim da para saber se era toque ou segurar.
//
//  A logica fica em update() (sem Arduino) para ser testada no PC.
// =============================================================================
#ifndef INPUT_BUTTON_HPP
#define INPUT_BUTTON_HPP

#include <stdint.h>

enum class ButtonEvent
{
    None,
    Click,
    LongPress,
    Repeat,
    LongRelease
};

class Button
{
    public:
        explicit Button(uint8_t pin, uint32_t holdMs = 0, uint32_t repeatMs = 0)
            : pin(pin), holdMs(holdMs), repeatMs(repeatMs) {}

        void begin();

        // Le o pino e chama update(). Chamar sempre (mesmo que o evento seja
        // ignorado, para o debounce acompanhar o estado do botao).
        ButtonEvent poll();

        // Estado confirmado (sem repique): true = apertado.
        bool isPressed() const { return stableState; }

        // Maquina de estados: pressed = leitura crua do pino, now = millis().
        ButtonEvent update(bool pressed, uint32_t now)
        {
            if (pressed != lastReading) {
                lastReading = pressed;
                lastChange = now;
            }

            // Leitura estavel ha DEBOUNCE_MS e diferente do estado confirmado: mudou.
            if (now - lastChange >= DEBOUNCE_MS && pressed != stableState) {
                stableState = pressed;
                if (holdMs == 0) {
                    return stableState ? ButtonEvent::Click : ButtonEvent::None;
                }
                if (stableState) {
                    pressedAt = now;
                    held = false;
                    return ButtonEvent::None;
                }
                return held ? ButtonEvent::LongRelease : ButtonEvent::Click;
            }

            if (holdMs == 0 || !stableState) {
                return ButtonEvent::None;
            }
            if (!held && now - pressedAt >= holdMs) {
                held = true;
                lastRepeat = now;
                return ButtonEvent::LongPress;
            }
            if (held && repeatMs > 0 && now - lastRepeat >= repeatMs) {
                lastRepeat = now;
                return ButtonEvent::Repeat;
            }
            return ButtonEvent::None;
        }

    private:
        static constexpr uint32_t DEBOUNCE_MS = 30;

        uint8_t pin;
        uint32_t holdMs;
        uint32_t repeatMs;

        bool stableState = false;   // estado confirmado (true = apertado)
        bool lastReading = false;   // ultima leitura crua
        uint32_t lastChange = 0;    // quando a leitura crua mudou
        uint32_t pressedAt = 0;     // quando o aperto foi confirmado
        bool held = false;          // ja passou de holdMs neste aperto
        uint32_t lastRepeat = 0;
};

#endif
