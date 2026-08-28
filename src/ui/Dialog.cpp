#include "src/ui/Dialog.h"
#include "src/board_config.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

void Dialog::ask(const char* title, const char* message, const char* yes) {
    _title     = title;
    _message   = message;
    _yes       = yes;
    _yesChosen = false;
    _open      = true;
}

bool Dialog::handle(AppEvent event) {
    if (isUp(event) || isDown(event)) _yesChosen = !_yesChosen;
    else if (event == AppEvent::BTN_SELECT_LONG) _open = false;
    else if (event == AppEvent::BTN_SELECT_SHORT) { _open = false; return _yesChosen; }
    return false;
}

void Dialog::render(TFT_eSPI& tft) {
    if (!_open) return;
    const ThemeColors& c = Theme::instance().colors();
    constexpr int16_t X = 6, Y = 36, W = SCREEN_WIDTH - 12, H = 66, BUTTON_W = 48;

    tft.fillRoundRect(X, Y, W, H, 6, c.surface);
    tft.drawRoundRect(X, Y, W, H, 6, c.primary);
    tft.setTextColor(c.text);
    Widgets::drawCentered(tft, _title, Y + 6, 2);
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, _message, Y + 27, 1);

    for (int i = 0; i < 2; i++) {
        const bool    chosen = (i == 1) == _yesChosen;
        const int16_t x = i ? X + W - 6 - BUTTON_W : X + 6, y = Y + H - 23;
        const char*   text = i ? _yes : "No";
        tft.fillRoundRect(x, y, BUTTON_W, 17, 3, chosen ? c.selection : c.background);
        tft.drawRoundRect(x, y, BUTTON_W, 17, 3, chosen ? c.selectionBorder : c.border);
        tft.setTextColor(chosen ? c.text : c.textMuted);
        tft.drawString(text, x + (BUTTON_W - tft.textWidth(text, 1)) / 2, y + 5, 1);
    }
}
