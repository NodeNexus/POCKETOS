#include "src/apps/tools/Calculator.h"
#include "src/board_config.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"
#include <math.h>
#include <stdlib.h>

static constexpr int DIGITS = 9;
static const char KEYS[5][5] = { "C<%/", "789*", "456-", "123+", "0.n=" };

void Calculator::clear() {
    strcpy(_entry, "0");
    _value    = 0;
    _stored   = 0;
    _operator = 0;
    _fresh    = true;
    _error    = false;
}

void Calculator::handle(AppEvent event) {
    if (isUp(event)) _row = (_row + 1) % 5;
    else if (isDown(event)) _column = (_column + 1) % 4;
    else if (event == AppEvent::BTN_SELECT_SHORT) press(KEYS[_row][_column]);
}

void Calculator::show(double value) {
    if (!isfinite(value) || fabs(value) >= 1e12) {
        clear();
        _error = true;
        strcpy(_entry, "Error");
        return;
    }
    // As many digits as fit, without zeros at the end.
    char text[32];
    snprintf(text, sizeof(text), "%.*g", DIGITS, value);
    if (strchr(text, 'e')) snprintf(text, sizeof(text), "%.4g", value);
    strlcpy(_entry, strcmp(text, "-0") ? text : "0", sizeof(_entry));
    _value = value;
}

void Calculator::calculate() {
    const double b = _value;
    switch (_operator) {
        case '+': show(_stored + b); break;
        case '-': show(_stored - b); break;
        case '*': show(_stored * b); break;
        case '/': show(b == 0 ? NAN : _stored / b); break;
        default: break;
    }
    _operator = 0;
}

void Calculator::press(char key) {
    if (key == 'C') return clear();
    if (_error) {
        if (!isdigit((unsigned char)key)) return;
        clear();
    }
    size_t length = strlen(_entry);

    if (isdigit((unsigned char)key) || key == '.') {
        if (_fresh) { strcpy(_entry, "0"); length = 1; _fresh = false; }
        int digits = 0;
        for (const char* p = _entry; *p; p++) digits += isdigit((unsigned char)*p) != 0;
        if (key == '.') {
            if (!strchr(_entry, '.')) strcat(_entry, ".");
        } else if (!strcmp(_entry, "0")) {
            _entry[0] = key;
        } else if (!strcmp(_entry, "-0")) {
            _entry[1] = key;
        } else if (digits < DIGITS) {
            _entry[length] = key;
            _entry[length + 1] = '\0';
        }
        _value = atof(_entry);
    } else if (key == '<') {
        if (_fresh || length <= 1 || (length == 2 && _entry[0] == '-')) strcpy(_entry, "0");
        else _entry[length - 1] = '\0';
        _value = atof(_entry);
        _fresh = false;
    } else if (key == 'n') {
        show(-_value);
    } else if (key == '%') {            // 200 + 10 % is 220, 50 % is 0.5
        show((_operator == '+' || _operator == '-') ? _stored * _value / 100 : _value / 100);
        _fresh = false;
    } else if (key == '=') {
        calculate();
        _fresh = true;
    } else {                            // + - * /
        if (_operator && !_fresh) calculate();
        if (_error) return;
        _stored   = _value;
        _operator = key;
        _fresh    = true;
    }
}

void Calculator::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    tft.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, CONTENT_HEIGHT, c.background);
    tft.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, 30, c.surface);
    tft.setTextColor(_error ? c.error : c.text);
    const uint8_t font = tft.textWidth(_entry, 4) <= SCREEN_WIDTH - 22 ? 4 : 2;
    tft.drawString(_entry, SCREEN_WIDTH - 6 - tft.textWidth(_entry, font), STATUS_BAR_HEIGHT + (font == 4 ? 5 : 8), font);
    if (_operator) {
        const char sign[2] = { _operator == '*' ? 'x' : _operator, '\0' };
        tft.setTextColor(c.primary);
        tft.drawString(sign, 5, STATUS_BAR_HEIGHT + 8, 2);
    }

    for (int row = 0; row < 5; row++) {
        for (int column = 0; column < 4; column++) {
            const char    key = KEYS[row][column];
            const int16_t x = 1 + column * 32, y = 44 + row * 17;
            const bool    chosen = row == _row && column == _column, digit = isdigit((unsigned char)key) || key == '.';
            char label[4] = { key, '\0' };
            if (key == '*') label[0] = 'x';
            if (key == 'n') strcpy(label, "+/-");
            if (key == '<') strcpy(label, "del");
            tft.fillRoundRect(x, y, 30, 16, 3, chosen ? c.selection : digit ? c.surfaceVariant : c.surface);
            if (chosen) tft.drawRoundRect(x, y, 30, 16, 3, c.selectionBorder);
            tft.setTextColor(chosen || digit ? c.text : c.primary);
            const uint8_t size = label[1] ? 1 : 2;
            tft.drawString(label, x + (30 - tft.textWidth(label, size)) / 2 + (size == 1), y + (size == 1 ? 4 : 0), size);
        }
    }
}
