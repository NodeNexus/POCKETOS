#pragma once
// AppManager.h: which app is open, and the way back.
//
// Apps lie on a stack with the home screen at the bottom.
//   Hold SELECT        one step back: the app's own inner page first, then the app closes
//   Hold SELECT longer home screen

#include <Arduino.h>
#include "src/apps/App.h"
#include "src/system_config.h"

class AppManager {
public:
    static AppManager& instance();

    void init(App* launcher);
    void update(uint32_t deltaMs);

    void launchApp(App* app);
    void exitCurrentApp();
    void goHome();

    App* currentApp() const { return _depth ? _stack[_depth - 1] : nullptr; }

private:
    AppManager() = default;

    App*    _stack[APP_STACK_MAX_DEPTH] = {};
    uint8_t _depth = 0;
};
