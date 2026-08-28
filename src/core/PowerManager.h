#pragma once
// PowerManager.h: dims the screen and switches it off when nobody presses a button.
//
// ACTIVE, then DIMMED after 20 s, then SLEEP (screen off). Any press goes back to ACTIVE. The press
// that wakes the screen does nothing else.

#include <Arduino.h>
#include "src/system_config.h"

enum class PowerState : uint8_t { ACTIVE, DIMMED, SLEEP };

class PowerManager {
public:
    static PowerManager& instance();

    void update();                      // call in every loop, after the buttons were read
    void reportActivity();              // starts the waiting time again and wakes the screen
    bool isSleeping() const { return _state == PowerState::SLEEP; }

private:
    PowerManager() = default;
    PowerState _state          = PowerState::ACTIVE;
    uint32_t   _lastActivityMs = 0;
};
