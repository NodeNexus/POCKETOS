#include "src/core/InputManager.h"

InputManager& InputManager::instance() {
    static InputManager inst;
    return inst;
}

void InputManager::init() {
    const uint8_t mode = BUTTON_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN;
    pinMode(PIN_BUTTON_UP, mode);
    pinMode(PIN_BUTTON_DOWN, mode);
    pinMode(PIN_BUTTON_SELECT, mode);
}

void InputManager::update() {
    poll(_up, PIN_BUTTON_UP, AppEvent::BTN_UP_SHORT, AppEvent::BTN_UP_LONG, AppEvent::BTN_UP_HELD, AppEvent::NONE);
    poll(_down, PIN_BUTTON_DOWN, AppEvent::BTN_DOWN_SHORT, AppEvent::BTN_DOWN_LONG, AppEvent::BTN_DOWN_HELD, AppEvent::NONE);
    poll(_select, PIN_BUTTON_SELECT, AppEvent::BTN_SELECT_SHORT, AppEvent::BTN_SELECT_LONG, AppEvent::NONE, AppEvent::BTN_SELECT_VERY_LONG);
}

void InputManager::poll(Button& b, uint8_t pin, AppEvent shortPress, AppEvent longPress, AppEvent held, AppEvent veryLong) {
    const uint32_t now = millis();
    const bool     raw = digitalRead(pin) == (BUTTON_ACTIVE_LOW ? LOW : HIGH);

    // A button bounces for a few milliseconds. Only believe a level that stays.
    if (raw != b.raw) { b.raw = raw; b.changedAt = now; }
    if (now - b.changedAt < BTN_DEBOUNCE_MS) return;

    if (b.raw && !b.pressed) {
        b.pressed   = true;
        b.pressedAt = now;
        b.stage     = 0;
        return;
    }
    if (!b.raw && b.pressed) {
        b.pressed = false;
        if (b.stage == 0) push(shortPress);
        return;
    }
    if (!b.pressed || b.stage == 2) return;

    const uint32_t duration = now - b.pressedAt;
    if (b.stage == 0 && duration >= BTN_LONG_PRESS_MS) {
        push(longPress);
        b.stage    = 1;
        b.repeatAt = now;
    } else if (b.stage == 1 && held != AppEvent::NONE && now - b.repeatAt >= BTN_REPEAT_INTERVAL_MS) {
        push(held);
        b.repeatAt = now;
    } else if (b.stage == 1 && veryLong != AppEvent::NONE && duration >= BTN_VERY_LONG_PRESS_MS) {
        push(veryLong);
        b.stage = 2;
    }
}

void InputManager::push(AppEvent event) {
    if (_count >= INPUT_QUEUE_SIZE) return;
    _queue[(_head + _count++) % INPUT_QUEUE_SIZE] = event;
}

AppEvent InputManager::popEvent() {
    if (!_count) return AppEvent::NONE;
    const AppEvent event = _queue[_head];
    _head = (_head + 1) % INPUT_QUEUE_SIZE;
    _count--;
    return event;
}

void InputManager::swallow() {
    clearEvents();
    _up.stage = _down.stage = _select.stage = 2;
}
