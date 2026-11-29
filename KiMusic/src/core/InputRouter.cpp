// =============================================================================
//  core/InputRouter.cpp  -  Implementacao (ver InputRouter.hpp)
// =============================================================================
#include "core/InputRouter.hpp"
#include "Config.hpp"

static const char *const LOCK_TEXT = "Travado";

bool InputRouter::touchEnabled() const
{
    return !device.isScreenOff() && !locked && (touchOn || menu.isOpen());
}

void InputRouter::report()
{
    bool touch = touchEnabled();
    if (touch != reportedTouch || locked != reportedLocked) {
        reportedTouch = touch;
        reportedLocked = locked;
        view.controlsChanged(locked, touch);
    }
}

void InputRouter::handle(const InputEvent &e)
{
    if (e.control == Control::Fn) {
        handleFn(e);
    } else if (e.control == Control::Power) {
        // Energia funciona sempre (inclusive travado).
        if (e.kind == InputKind::Click) {
            if (device.isScreenOff()) {
                device.screenOn();
            } else {
                device.screenOff();
                touchOn = false;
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
            if (device.isScreenOff()) device.screenOn();
            view.notice(LOCK_TEXT);
        }
    } else if (fnDown) {
        handleCombo(e);
    } else if (device.isScreenOff()) {
        if (e.control == Control::Play && e.kind == InputKind::Click && Config::SCREEN_OFF_KEEPS_CONTROLS) {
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

void InputRouter::handleFn(const InputEvent &e)
{
    if (e.kind == InputKind::Down) {
        fnDown = true;
        fnSince = e.timeMs;
        fnUsed = false;
        fnLockDone = false;
        return;
    }
    if (e.kind != InputKind::Up || !fnDown) {
        return;
    }
    fnDown = false;
    if (brightnessChanged) {
        brightnessChanged = false;
        device.saveSettings();   // brilho: grava uma vez, ao soltar o FN
    }
    if (fnUsed || fnLockDone || e.timeMs - fnSince >= FN_TAP_MS) {
        return;   // foi modificador, trava ou segurou demais: nao liga o toque
    }
    if (locked) {
        view.notice(LOCK_TEXT);
    } else if (device.isScreenOff()) {
        device.screenOn();
    } else {
        touchOn = true;
        touchUntil = e.timeMs + TOUCH_MS;
    }
}

void InputRouter::handleCombo(const InputEvent &e)
{
    fnUsed = true;
    if (e.kind != InputKind::Click) {
        return;   // combinacoes sao toques
    }
    if (device.isScreenOff()) {
        device.screenOn();
        return;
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
        case Control::Wheel:
            // [DECISAO] girar a interface (retrato): precisa dos layouts 240x320.
            view.notice("Retrato: ainda não disponível");
            break;
        default:
            return;
    }
    blink = true;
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
            } else if (e.kind == InputKind::Hold && Config::WHEEL_HOLD_OPENS_LIBRARY) {
                menu.openTracks();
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
    } else if (fnDown) {
        fnUsed = true;
        if (device.isScreenOff()) {
            device.screenOn();
        } else {
            device.setBrightness(device.brightness() + steps * BRIGHTNESS_STEP);
            brightnessChanged = true;
        }
    } else if (device.isScreenOff()) {
        if (Config::SCREEN_OFF_KEEPS_CONTROLS) {
            player.changeVolume(steps);
            markDirty(now);
        } else {
            device.screenOn();
        }
    } else if (menu.isOpen()) {
        menu.rotate(steps);
    } else {
        player.changeVolume(steps);
        markDirty(now);
    }
    report();
}

void InputRouter::touched(uint32_t now)
{
    if (touchOn) {
        touchUntil = now + TOUCH_MS;
    }
}

void InputRouter::update(uint32_t now)
{
    if (touchOn && ((int32_t)(now - touchUntil) >= 0 || device.isScreenOff())) {
        touchOn = false;
    }
    if (Config::FN_HOLD_LOCKS && fnDown && !fnUsed && !fnLockDone && now - fnSince >= FN_LOCK_MS) {
        fnLockDone = true;
        locked = !locked;
        touchOn = false;
        blink = true;
        view.notice(locked ? LOCK_TEXT : "Destravado");
    }
    if (settingsDirty && now - dirtySince >= SAVE_DELAY_MS) {
        settingsDirty = false;
        device.saveSettings();
    }
    report();
}
