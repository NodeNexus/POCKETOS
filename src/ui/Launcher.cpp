#include "src/ui/Launcher.h"
#include "src/apps/AppIcons.h"
#include "src/board_config.h"
#include "src/core/AppManager.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"

static constexpr int16_t CELL_W = 42, CELL_H = 38, GRID_LEFT = 1, GRID_TOP = STATUS_BAR_HEIGHT + 1;

const AppInfo Launcher::_info = { "Home", nullptr };

void Launcher::registerApp(App* app) {
    if (_count < MAX_APPS) _apps[_count++] = app;
}

void Launcher::runBackground() {
    for (uint8_t i = 0; i < _count; i++) _apps[i]->background();
}

void Launcher::handleInput(AppEvent event) {
    if (!_count) return;
    if (isUp(event)) _selected = (_selected + _count - 1) % _count;
    else if (isDown(event)) _selected = (_selected + 1) % _count;
    else if (event == AppEvent::BTN_SELECT_SHORT) AppManager::instance().launchApp(_apps[_selected]);
}

void Launcher::render(TFT_eSPI& tft) {
    StatusBar::render(tft);
    tft.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, CONTENT_HEIGHT, Theme::instance().colors().background);

    const uint8_t row = _selected / COLUMNS;
    if (row < _topRow) _topRow = row;
    if (row >= _topRow + ROWS) _topRow = row - ROWS + 1;
    for (uint8_t place = 0; place < COLUMNS * ROWS; place++) {
        const uint8_t i = _topRow * COLUMNS + place;
        if (i < _count) drawCell(tft, place, *_apps[i], i == _selected);
    }
}

void Launcher::drawCell(TFT_eSPI& tft, uint8_t place, App& app, bool selected) {
    const ThemeColors& c = Theme::instance().colors();
    const int16_t x = GRID_LEFT + place % COLUMNS * CELL_W, y = GRID_TOP + place / COLUMNS * CELL_H;
    const int16_t left = x + (CELL_W - ICON_WIDTH) / 2, top = y + 4;

    if (selected) {
        tft.fillRoundRect(left - 5, top - 3, ICON_WIDTH + 10, ICON_HEIGHT + 6, 5, c.surfaceVariant);
        tft.drawRoundRect(left - 5, top - 3, ICON_WIDTH + 10, ICON_HEIGHT + 6, 5, c.selectionBorder);
    }
    if (app.getInfo().icon) drawIcon(tft, app.getInfo().icon, left, top, selected ? c.primary : c.text);

    const char* name = app.getInfo().name;
    tft.setTextColor(selected ? c.text : c.textMuted);
    tft.drawString(name, x + (CELL_W + 1 - tft.textWidth(name, 1)) / 2, y + CELL_H - 11, 1);
}
