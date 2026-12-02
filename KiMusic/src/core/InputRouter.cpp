// =============================================================================
//  core/InputRouter.cpp  -  Implementacao (ver InputRouter.hpp)
// =============================================================================
#include "core/InputRouter.hpp"

static const char *const LOCK_TEXT = "Travado";

void InputRouter::report()
{
    if (locked != reportedLocked) {
        reportedLocked = locked;
        view.controlsChanged(locked);
    }
}

void InputRouter::handle(const InputEvent &e)
{
    if (e.control == Control::Fn) {
        handleFn(e);
    } else if (e.control == Control::Wheel && (e.kind == InputKind::Down || e.kind == InputKind::Up)) {
        handleWheelEdge(e);   // acompanha a coroa mesmo travado (nao fica "segurada" depois)
    } else if (e.control == Control::Power) {
        // Energia funciona sempre (inclusive travado).
        peeking = false;
        if (e.kind == InputKind::Click) {
            if (device.isScreenOff()) {
                device.screenOn();
            } else {
                device.screenOff();
            }
        } else if (e.kind == InputKind::Hold) {
            device.screenOn();
            view.notice("Solte para desligar");
        } else if (e.kind == InputKind::HoldRelease) {
            if (settingsDirty) device.saveSettings();
            settingsDirty = false;
            device.powerOff();
        }
    } else if (locked) {
        if (e.kind == InputKind::Click || e.kind == InputKind::Hold) {
            if (device.isScreenOff()) {
                device.screenOn();   // so mostra o cadeado e apaga de novo (update)
                peeking = true;
                peekUntil = e.timeMs + LOCK_PEEK_MS;
            }
            view.notice(LOCK_TEXT);
        }
    } else if (e.control == Control::Wheel && wheelUsed) {
        // soltou a coroa depois de usa-la como modificador: nao abre menu nem lista
    } else if (comboActive()) {
        handleCombo(e);
    } else if (device.isScreenOff()) {
        if (e.control == Control::Play && e.kind == InputKind::Click) {   // Play funciona com a tela apagada
            player.togglePlay();
        } else if (e.kind == InputKind::Click || e.kind == InputKind::Hold) {
            device.screenOn();   // o primeiro toque so acende a tela
        }
    } else if (menu.isOpen()) {
        handleMenu(e);
    } else {
        handlePlayer(e);
    }
    report();
}

// FN e uma chave com trava: Down = ligada (trava), Up = desligada. O App manda o
// estado lido no boot como um Down, entao ligar o aparelho com a FN ligada ja trava.
void InputRouter::handleFn(const InputEvent &e)
{
    bool lock = e.kind == InputKind::Down;
    if ((e.kind != InputKind::Down && e.kind != InputKind::Up) || lock == locked) {
        return;
    }
    locked = lock;
    peeking = false;
    view.notice(locked ? LOCK_TEXT : "Destravado");
}

void InputRouter::handleWheelEdge(const InputEvent &e)
{
    if (e.kind == InputKind::Down) {
        wheelDown = true;
        wheelUsed = false;
        return;
    }
    wheelDown = false;
    wheelUsed = false;   // o Click/HoldRelease desta soltura ja chegou antes do Up
    if (brightnessChanged) {
        brightnessChanged = false;
        device.saveSettings();   // brilho: grava uma vez, ao soltar a coroa
    }
}

void InputRouter::handleCombo(const InputEvent &e)
{
    if (e.control == Control::Wheel) {
        handlePlayer(e);   // a propria coroa (ainda nao usada como modificador)
        return;
    }
    wheelUsed = true;
    if (e.kind != InputKind::Click) {
        return;   // combinacoes sao toques (segurar Anterior/Proxima nao avanca)
    }
    switch (e.control) {
        case Control::Play: {
            bool on = player.shuffle() == ShuffleMode::Off;
            player.setShuffle(on ? ShuffleMode::Playlist : ShuffleMode::Off);
            view.notice(on ? "Aleatório: ligado" : "Aleatório: desligado");
            break;
        }
        case Control::Next:
            player.cycleRepeat();
            markDirty(e.timeMs);
            view.notice(std::string("Repetir: ") + repeatModeName(player.repeat()));
            break;
        case Control::Previous:
            view.notice(menu.addFavorite());
            break;
        default:
            break;
    }
}

void InputRouter::handleMenu(const InputEvent &e)
{
    if (e.kind != InputKind::Click) {
        return;
    }
    switch (e.control) {
        case Control::Wheel:    menu.select(); break;
        case Control::Previous: menu.back();   break;
        case Control::Play:     menu.close();  break;
        default:                               break;
    }
}

void InputRouter::handlePlayer(const InputEvent &e)
{
    bool hold = e.kind == InputKind::Hold || e.kind == InputKind::Repeat;
    switch (e.control) {
        case Control::Wheel:
            if (e.kind == InputKind::Click) {
                menu.open();
            } else if (e.kind == InputKind::HoldRelease) {
                menu.openTracks();   // ao soltar: ate la a coroa ainda pode virar modificador
            }
            break;
        case Control::Previous:
            if (e.kind == InputKind::Click) player.previous();
            else if (hold)                  player.seekBy(-1);
            break;
        case Control::Next:
            if (e.kind == InputKind::Click) player.next();
            else if (hold)                  player.seekBy(+1);
            break;
        case Control::Play:
            if (e.kind == InputKind::Click) player.togglePlay();
            break;
        default:
            break;
    }
}

void InputRouter::rotate(int steps, uint32_t now)
{
    if (steps == 0) {
        return;
    }
    if (locked) {
        view.notice(LOCK_TEXT);
    } else if (comboActive()) {
        wheelUsed = true;
        device.setBrightness(device.brightness() + steps * BRIGHTNESS_STEP);
        brightnessChanged = true;
    } else if (device.isScreenOff()) {
        player.changeVolume(steps);   // volume funciona com a tela apagada (como no Walkman)
        markDirty(now);
    } else if (menu.isOpen()) {
        menu.rotate(steps);
    } else {
        player.changeVolume(steps);
        markDirty(now);
    }
    report();
}

void InputRouter::update(uint32_t now)
{
    if (peeking && (int32_t)(now - peekUntil) >= 0) {
        peeking = false;
        if (!device.isScreenOff()) device.screenOff();
    }
    if (settingsDirty && now - dirtySince >= SAVE_DELAY_MS) {
        settingsDirty = false;
        device.saveSettings();
    }
    report();
}
