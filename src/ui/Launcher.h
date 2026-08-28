#pragma once
// Launcher.h: the home screen, nine icons in three rows.
//
// UP and DOWN move through the icons one after another, SELECT opens. More than nine apps scroll.
// A cell has room for 7 letters. Names that long belong into the middle column, so that they do not touch.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/apps/App.h"

class Launcher : public App {
public:
    void registerApp(App* app);
    void runBackground();               // gives every app its background() call

    const AppInfo& getInfo() const override { return _info; }
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;

private:
    static constexpr uint8_t COLUMNS = 3, ROWS = 3, MAX_APPS = 18;

    void drawCell(TFT_eSPI& tft, uint8_t place, App& app, bool selected);

    App*    _apps[MAX_APPS] = {};
    uint8_t _count    = 0;
    uint8_t _selected = 0;
    uint8_t _topRow   = 0;
    static const AppInfo _info;
};
