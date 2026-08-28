#pragma once
// InputManager.h: turns the three buttons into events.
//
// Every button gives a short press when it is released, a long press after 0.8 s, and SELECT also
// a very long press after 2 s. UP and DOWN repeat while they stay pressed.
// The events wait in a small queue until AppManager hands them to the open app.

#include <Arduino.h>
#include "src/apps/App.h"
#include "src/board_config.h"
#include "src/system_config.h"

static constexpr uint8_t INPUT_QUEUE_SIZE = 16;

class InputManager {
public:
    static InputManager& instance();

    void init();
    void update();                      // reads the buttons; call in every loop

    bool     hasEvent() const { return _count > 0; }
    AppEvent popEvent();
    void     clearEvents() { _head = _count = 0; }

    bool isUpPressed()     const { return _up.pressed; }
    bool isDownPressed()   const { return _down.pressed; }
    bool isSelectPressed() const { return _select.pressed; }
    bool anyPressed()      const { return _up.pressed || _down.pressed || _select.pressed; }

    // Drops waiting events and the rest of the current press. Used for the press that wakes the screen.
    void swallow();

private:
    struct Button {
        bool     pressed   = false;     // after debouncing
        bool     raw       = false;     // last reading of the pin
        uint8_t  stage     = 0;         // 0 fresh press, 1 long press sent, 2 nothing more to send
        uint32_t changedAt = 0;
        uint32_t pressedAt = 0;
        uint32_t repeatAt  = 0;
    };

    InputManager() = default;
    void poll(Button& b, uint8_t pin, AppEvent shortPress, AppEvent longPress, AppEvent held, AppEvent veryLong);
    void push(AppEvent event);

    Button   _up, _down, _select;
    AppEvent _queue[INPUT_QUEUE_SIZE];
    uint8_t  _head = 0, _count = 0;
};
