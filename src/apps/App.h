#pragma once
// App.h: the base class of every app.
//
// AppManager calls these functions. Apps are created once and stay in memory; opening an app calls
// onEnter(), closing it calls onExit().

#include <Arduino.h>
#include <TFT_eSPI.h>

enum class AppEvent : uint8_t {
    NONE = 0,
    BTN_UP_SHORT,
    BTN_UP_LONG,
    BTN_UP_HELD,            // repeats while UP stays pressed
    BTN_DOWN_SHORT,
    BTN_DOWN_LONG,
    BTN_DOWN_HELD,
    BTN_SELECT_SHORT,       // open, confirm
    BTN_SELECT_LONG,        // back
    BTN_SELECT_VERY_LONG,   // home screen
};

inline bool isUp(AppEvent e)   { return e == AppEvent::BTN_UP_SHORT   || e == AppEvent::BTN_UP_HELD; }
inline bool isDown(AppEvent e) { return e == AppEvent::BTN_DOWN_SHORT || e == AppEvent::BTN_DOWN_HELD; }

struct AppInfo {
    const char*        name;
    const char* const* icon;        // see AppIcons.h
};

class App {
public:
    virtual ~App() = default;

    virtual const AppInfo& getInfo() const = 0;

    virtual void onEnter() {}
    virtual void onExit() {}

    // Called in every loop while the app is open.
    virtual void update(uint32_t deltaMs) { (void)deltaMs; }

    // Called about 30 times a second. Draw the whole screen; only what changed is sent to the display.
    virtual void render(TFT_eSPI& tft) = 0;

    virtual void handleInput(AppEvent event) { (void)event; }

    // Called in every loop for every app, also while it is closed. The timer needs this.
    virtual void background() {}

    // Return true while the app shows an inner page. A long press on SELECT then arrives in
    // handleInput() as "back". Otherwise it closes the app.
    virtual bool handlesBack() const { return false; }

    // Return true to stop the screen from switching off, for example during a game.
    virtual bool keepsScreenOn() const { return false; }

    // An app sets this to close itself.
    bool requestExit = false;
};
