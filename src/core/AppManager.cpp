#include "src/core/AppManager.h"
#include "src/core/DisplayManager.h"
#include "src/core/InputManager.h"
#include "src/debug.h"

AppManager& AppManager::instance() {
    static AppManager inst;
    return inst;
}

void AppManager::init(App* launcher) {
    _stack[0] = launcher;
    _depth    = 1;
    launcher->onEnter();
}

void AppManager::update(uint32_t deltaMs) {
    InputManager& input = InputManager::instance();

    while (input.hasEvent()) {
        App*     app   = currentApp();
        AppEvent event = input.popEvent();

        if (_depth > 1 && event == AppEvent::BTN_SELECT_VERY_LONG) { goHome(); break; }
        if (_depth > 1 && event == AppEvent::BTN_SELECT_LONG && !app->handlesBack()) { exitCurrentApp(); break; }

        app->handleInput(event);
        if (currentApp() != app) break;                 // the press opened another app
        if (app->requestExit) { exitCurrentApp(); break; }
    }

    App* app = currentApp();
    app->update(deltaMs);
    if (app->requestExit) exitCurrentApp();
}

void AppManager::launchApp(App* app) {
    if (!app || _depth >= APP_STACK_MAX_DEPTH) return;
    if (currentApp()) currentApp()->onExit();
    _stack[_depth++] = app;
    app->requestExit = false;
    app->onEnter();
    InputManager::instance().clearEvents();
    DisplayManager::instance().slide(+1);
    LOG_INFO("Opened %s", app->getInfo().name);
}

void AppManager::exitCurrentApp() {
    if (_depth <= 1) return;
    currentApp()->requestExit = false;
    currentApp()->onExit();
    _depth--;
    currentApp()->onEnter();
    InputManager::instance().clearEvents();
    DisplayManager::instance().slide(-1);
}

void AppManager::goHome() {
    if (_depth <= 1) return;
    currentApp()->onExit();
    _depth = 1;
    currentApp()->onEnter();
    InputManager::instance().clearEvents();
    DisplayManager::instance().slide(-1);
}
