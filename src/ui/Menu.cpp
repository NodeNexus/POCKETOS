#include "src/ui/Menu.h"
#include "src/board_config.h"
#include "src/ui/TextUtils.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

static constexpr uint8_t ROWS = BODY_HEIGHT / MENU_ROW_H;

void Menu::clear() { _count = _selected = _top = 0; }

void Menu::rebuild() { _count = 0; }

void Menu::addItem(const String& label, const String& value) {
    if (_count >= MENU_MAX_ITEMS) return;
    Item& item = _items[_count++];
    strlcpy(item.label, toPlainText(label.c_str()).c_str(), sizeof(item.label));
    strlcpy(item.value, value.c_str(), sizeof(item.value));
}

bool Menu::handle(AppEvent event) {
    if (!isUp(event) && !isDown(event)) return false;
    if (_count) _selected = (_selected + (isDown(event) ? 1 : _count - 1)) % _count;
    return true;
}

void Menu::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    if (_selected >= _count) _selected = _count ? _count - 1 : 0;
    if (_selected < _top) _top = _selected;
    if (_selected >= _top + ROWS) _top = _selected - ROWS + 1;
    if (_top + ROWS > _count) _top = _count > ROWS ? _count - ROWS : 0;

    const bool scrolls = _count > ROWS;
    const int16_t right = SCREEN_WIDTH - (scrolls ? 6 : 3);
    for (uint8_t i = 0; i < ROWS && _top + i < _count; i++) {
        const Item&   item = _items[_top + i];
        const bool    selected = _top + i == _selected;
        const int16_t y = BODY_TOP + 2 + i * MENU_ROW_H;
        if (selected) {
            tft.fillRoundRect(2, y, right - 2, MENU_ROW_H - 2, 3, c.selection);
            tft.fillRect(2, y, 3, MENU_ROW_H - 2, c.selectionBorder);
        }
        const int16_t valueWidth = tft.textWidth(item.value, 1);
        tft.setTextColor(c.text);
        tft.drawString(fitText(item.label, right - 14 - (valueWidth ? valueWidth + 6 : 0)), 9, y + 4, 1);
        tft.setTextColor(selected ? c.text : c.textMuted);
        tft.drawString(item.value, right - 5 - valueWidth, y + 4, 1);
    }
    if (scrolls) Widgets::drawScrollbar(tft, SCREEN_WIDTH - 3, BODY_TOP + 2, BODY_HEIGHT - 4, _count, ROWS, _top);
}
