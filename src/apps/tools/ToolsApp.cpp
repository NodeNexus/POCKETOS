#include "src/apps/tools/ToolsApp.h"
#include "src/apps/AppIcons.h"
#include "src/core/NotificationManager.h"
#include "src/core/PowerManager.h"
#include "src/core/TimeManager.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

static constexpr uint32_t RING_MS = 10000;

const AppInfo ToolsApp::_info = { "Tools", ICON_TOOLS };

ToolsApp::ToolsApp() {
    for (const char* name : { "Clock", "Stopwatch", "Timer", "Calculator" }) _menu.addItem(name, ">");
}

void ToolsApp::onEnter() { _page = Page::Menu; }

bool ToolsApp::keepsScreenOn() const {
    return _page == Page::Clock || (_page == Page::Stopwatch && _watchRuns) || (_page == Page::Timer && _timerRuns);
}

uint32_t ToolsApp::timerLeftMs() const {
    if (_timerRuns) return max<int32_t>(0, _timerEnd - millis());
    return _timerPaused ? _timerPaused : _timerMinutes * 60000UL;
}

void ToolsApp::background() {
    if (_rangAt && millis() - _rangAt > RING_MS) _rangAt = 0;
    if (!_timerRuns || (int32_t)(millis() - _timerEnd) < 0) return;
    _timerRuns   = false;
    _timerPaused = 0;
    _rangAt      = millis() | 1;
    PowerManager::instance().reportActivity();              // switches the screen on
    NotificationManager::instance().push("Time is up!", RING_MS);
}

void ToolsApp::handleInput(AppEvent event) {
    if (event == AppEvent::BTN_SELECT_LONG) { _page = Page::Menu; return; }
    const bool select = event == AppEvent::BTN_SELECT_SHORT;

    switch (_page) {
        case Page::Menu:
            if (!_menu.handle(event) && select) _page = (Page)_menu.getSelected();
            break;

        case Page::Clock:
            if (select) _page = Page::Menu;
            break;

        case Page::Stopwatch:
            if (select) {
                _watchMs    = stopwatchMs();
                _watchStart = millis();
                _watchRuns  = !_watchRuns;
            } else if (event == AppEvent::BTN_DOWN_SHORT && !_watchRuns) {
                _watchMs = 0;
            }
            break;

        case Page::Timer:
            _rangAt = 0;
            if (select) {
                if (_timerRuns) _timerPaused = max<uint32_t>(1, timerLeftMs());
                else _timerEnd = millis() + timerLeftMs();
                _timerRuns = !_timerRuns;
            } else if (!_timerRuns && (isUp(event) || isDown(event))) {
                if (!_timerPaused) _timerMinutes = constrain(_timerMinutes + (isUp(event) ? 1 : -1), 1, 99);
                _timerPaused = 0;                           // the first press goes back to the full time
            }
            break;

        case Page::Calculator:
            _calculator.handle(event);
            break;
    }
}

void ToolsApp::render(TFT_eSPI& tft) {
    StatusBar::render(tft);
    switch (_page) {
        case Page::Menu:       Widgets::drawHeader(tft, "Tools"); _menu.render(tft); break;
        case Page::Clock:      drawClock(tft); break;
        case Page::Stopwatch:  drawStopwatch(tft); break;
        case Page::Timer:      drawTimer(tft); break;
        case Page::Calculator: _calculator.render(tft); break;
    }
}

void ToolsApp::drawClock(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    Widgets::drawHeader(tft, "Clock");
    struct tm t;
    if (!TimeManager::instance().getLocal(t)) {
        return Widgets::drawMessage(tft, "The time comes from\nthe internet.\n\nSet up Wi-Fi in\nSetup > Wi-Fi", c.textMuted);
    }
    char text[16];
    TimeManager::instance().getTimeString(text, sizeof(text));
    tft.setTextColor(c.primary);
    Widgets::drawCentered(tft, text, 40, 6);
    Widgets::drawBar(tft, 14, 88, SCREEN_WIDTH - 28, 2, t.tm_sec * 100 / 59, c.primary);
    TimeManager::instance().getDateString(text, sizeof(text));
    tft.setTextColor(c.text);
    Widgets::drawCentered(tft, text, 98, 2);
}

void ToolsApp::drawStopwatch(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const uint32_t ms = stopwatchMs();
    Widgets::drawHeader(tft, "Stopwatch");
    char text[16];
    if (ms < 3600000) snprintf(text, sizeof(text), "%02lu:%02lu.%lu", (unsigned long)(ms / 60000), (unsigned long)(ms / 1000 % 60), (unsigned long)(ms / 100 % 10));
    else snprintf(text, sizeof(text), "%lu:%02lu:%02lu", (unsigned long)(ms / 3600000), (unsigned long)(ms / 60000 % 60), (unsigned long)(ms / 1000 % 60));
    tft.setTextColor(_watchRuns ? c.primary : c.text);
    Widgets::drawCentered(tft, text, 54, 4);
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, _watchRuns ? "SELECT: stop" : "SELECT: start", 96, 1);
    if (!_watchRuns && ms) Widgets::drawCentered(tft, "DOWN: back to zero", 108, 1);
}

void ToolsApp::drawTimer(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    const uint32_t seconds = (timerLeftMs() + 999) / 1000;
    Widgets::drawHeader(tft, "Timer");
    if (_rangAt && (millis() - _rangAt) / 400 % 2 == 0) tft.fillRect(0, BODY_TOP, SCREEN_WIDTH, BODY_HEIGHT, c.selection);

    char text[16];
    snprintf(text, sizeof(text), "%02lu:%02lu", (unsigned long)(seconds / 60), (unsigned long)(seconds % 60));
    tft.setTextColor(_timerRuns || _rangAt ? c.primary : c.text);
    Widgets::drawCentered(tft, _rangAt ? "00:00" : text, 40, 6);
    if (_timerRuns || _timerPaused) Widgets::drawBar(tft, 14, 88, SCREEN_WIDTH - 28, 3, timerLeftMs() / (_timerMinutes * 600), c.primary);
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, _timerRuns ? "SELECT: pause" : _timerPaused ? "SELECT: go on" : "SELECT: start", 98, 1);
    if (!_timerRuns) Widgets::drawCentered(tft, _timerPaused ? "UP/DOWN: start over" : "UP/DOWN: minutes", 110, 1);
}
