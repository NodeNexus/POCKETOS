#pragma once
// ToolsApp.h: clock, stopwatch, timer and calculator.
//
// Stopwatch and timer keep running while another app is open. The timer reports with a message and
// switches the screen on.

#include "src/apps/App.h"
#include "src/apps/tools/Calculator.h"
#include "src/ui/Menu.h"

class ToolsApp : public App {
public:
    ToolsApp();

    const AppInfo& getInfo() const override { return _info; }
    void onEnter() override;
    void background() override;
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;
    bool handlesBack() const override { return _page != Page::Menu; }
    bool keepsScreenOn() const override;

private:
    enum class Page : uint8_t { Clock, Stopwatch, Timer, Calculator, Menu };

    uint32_t stopwatchMs() const { return _watchMs + (_watchRuns ? millis() - _watchStart : 0); }
    uint32_t timerLeftMs() const;

    void drawClock(TFT_eSPI& tft);
    void drawStopwatch(TFT_eSPI& tft);
    void drawTimer(TFT_eSPI& tft);

    Page       _page = Page::Menu;
    Menu       _menu;
    Calculator _calculator;

    bool     _watchRuns  = false;
    uint32_t _watchStart = 0;
    uint32_t _watchMs    = 0;           // time from earlier runs

    uint8_t  _timerMinutes = 5;
    bool     _timerRuns    = false;
    uint32_t _timerEnd     = 0;
    uint32_t _timerPaused  = 0;         // what is left while it is paused; 0 when it is not
    uint32_t _rangAt       = 0;         // when it ended, for the flashing screen

    static const AppInfo _info;
};
