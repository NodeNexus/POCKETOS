#include "src/core/PowerManager.h"
#include "src/core/DisplayManager.h"
#include "src/core/InputManager.h"
#include "src/core/SettingsManager.h"

PowerManager& PowerManager::instance() {
    static PowerManager inst;
    return inst;
}

void PowerManager::update() {
    InputManager& input = InputManager::instance();
    if (input.anyPressed() || input.hasEvent()) {
        if (isSleeping()) input.swallow();
        reportActivity();
        return;
    }

    const uint32_t off  = SettingsManager::instance().getSleepTimeout();   // 0 means never
    const uint32_t idle = millis() - _lastActivityMs;
    if (!off) return;

    if (_state == PowerState::ACTIVE && idle >= min(off / 2, (uint32_t)POWER_DIM_TIMEOUT_MS)) {
        _state = PowerState::DIMMED;
        DisplayManager::instance().fadeTo(POWER_DIM_BRIGHTNESS, 400);
    } else if (_state == PowerState::DIMMED && idle >= off) {
        _state = PowerState::SLEEP;
        DisplayManager::instance().setBacklightOn(false);
    }
}

void PowerManager::reportActivity() {
    _lastActivityMs = millis();
    if (_state == PowerState::ACTIVE) return;
    _state = PowerState::ACTIVE;
    DisplayManager::instance().setBrightness(SettingsManager::instance().getBrightness());
}
