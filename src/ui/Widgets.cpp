#include "src/ui/Widgets.h"
#include "src/debug.h"
#include "src/ui/TextUtils.h"

namespace Widgets {

void drawHeader(TFT_eSPI& tft, const char* title) {
    const ThemeColors& c = Theme::instance().colors();
    tft.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, CONTENT_HEIGHT, c.background);
    tft.fillRect(0, STATUS_BAR_HEIGHT, SCREEN_WIDTH, HEADER_HEIGHT - 1, c.surface);
    tft.drawFastHLine(0, STATUS_BAR_HEIGHT + HEADER_HEIGHT - 1, SCREEN_WIDTH, c.border);
    tft.setTextColor(c.text);
    if (tft.textWidth(title, 2) <= SCREEN_WIDTH - 8) drawCentered(tft, title, STATUS_BAR_HEIGHT + 1, 2);
    else drawCentered(tft, fitText(title, SCREEN_WIDTH - 8), STATUS_BAR_HEIGHT + 5, 1);
}

void drawCentered(TFT_eSPI& tft, const String& text, int16_t y, uint8_t font) {
    const int16_t width = tft.textWidth(text, font);
    if (width > SCREEN_WIDTH) LOG_WARN("Text is wider than the screen: %s", text.c_str());
    tft.drawString(text, (SCREEN_WIDTH - width) / 2, y, font);
}

void drawMessage(TFT_eSPI& tft, const char* text, uint16_t color) {
    int lines = 1;
    for (const char* p = text; *p; p++) if (*p == '\n') lines++;
    int16_t y = BODY_TOP + (BODY_HEIGHT - lines * 12) / 2;
    tft.setTextColor(color);
    String all(text);
    for (int from = 0; from <= (int)all.length();) {
        int to = all.indexOf('\n', from);
        if (to < 0) to = all.length();
        drawCentered(tft, all.substring(from, to), y, 1);
        y += 12;
        from = to + 1;
    }
}

void drawBar(TFT_eSPI& tft, int16_t x, int16_t y, int16_t w, int16_t h, int percent, uint16_t color) {
    const ThemeColors& c = Theme::instance().colors();
    tft.fillRect(x, y, w, h, c.surfaceVariant);
    tft.fillRect(x, y, w * constrain(percent, 0, 100) / 100, h, color);
}

void drawScrollbar(TFT_eSPI& tft, int16_t x, int16_t y, int16_t h, int total, int visible, int offset) {
    if (total <= visible) return;
    const ThemeColors& c = Theme::instance().colors();
    const int16_t thumb = max(6, h * visible / total);
    tft.fillRect(x, y, 2, h, c.border);
    tft.fillRect(x, y + (h - thumb) * offset / (total - visible), 2, thumb, c.primary);
}

void drawSignalBars(TFT_eSPI& tft, int16_t x, int16_t y, uint8_t strength, uint16_t color, uint16_t dim) {
    for (uint8_t i = 0; i < 4; i++) {
        const int16_t h = 3 + i * 2;
        tft.fillRect(x + i * 4, y + 9 - h, 3, h, i < strength ? color : dim);
    }
}

void drawChart(TFT_eSPI& tft, int16_t x, int16_t y, int16_t w, int16_t h,
               const int16_t* values, int count, int low, int high, uint16_t color) {
    const ThemeColors& c = Theme::instance().colors();
    tft.drawFastHLine(x, y + h - 1, w, c.border);
    for (int i = 1; i < count; i++) {
        const int16_t x0 = x + (i - 1) * (w - 1) / (count - 1), x1 = x + i * (w - 1) / (count - 1);
        const int16_t y0 = y + h - 2 - (constrain(values[i - 1], low, high) - low) * (h - 2) / (high - low);
        const int16_t y1 = y + h - 2 - (constrain(values[i], low, high) - low) * (h - 2) / (high - low);
        tft.drawLine(x0, y0, x1, y1, color);
    }
}

void drawWeather(TFT_eSPI& tft, int16_t cx, int16_t cy, int code, bool daylight, uint8_t s) {
    const ThemeColors& c = Theme::instance().colors();
    const uint16_t sun = c.warning, cloud = c.textMuted, wet = c.primary;

    const bool clear = code <= 1, partly = code == 2;
    if (clear || partly) {
        const int16_t x = partly ? cx - 4 * s : cx, y = partly ? cy - 3 * s : cy, r = (partly ? 4 : 5) * s;
        if (daylight) {
            tft.fillCircle(x, y, r, sun);
            static const int8_t rays[8][2] = { {0,-10}, {7,-7}, {10,0}, {7,7}, {0,10}, {-7,7}, {-10,0}, {-7,-7} };
            for (auto& ray : rays)          // eight rays, two pixels long
                tft.drawLine(x + ray[0] * (r + 2 * s) / 10, y + ray[1] * (r + 2 * s) / 10,
                             x + ray[0] * (r + 4 * s) / 10, y + ray[1] * (r + 4 * s) / 10, sun);
        } else {
            tft.fillCircle(x, y, r, sun);   // the moon: a circle with a bite
            tft.fillCircle(x + r / 2 + 1, y - r / 3, r, c.background);
        }
        if (clear) return;
    }

    const int16_t y = cy + (partly ? 2 * s : -2 * s);
    tft.fillCircle(cx - 4 * s, y + s, 3 * s, cloud);
    tft.fillCircle(cx + s, y - s, 4 * s, cloud);
    tft.fillCircle(cx + 6 * s, y + s, 3 * s, cloud);
    tft.fillRect(cx - 4 * s, y + s, 10 * s + 1, 3 * s + 1, cloud);
    if (code <= 3) return;

    const int16_t below = y + 6 * s;
    if (code == 45 || code == 48) {                                     // fog
        for (int i = 0; i < 2; i++) tft.fillRect(cx - 7 * s, below + i * 3 * s, 16 * s, s, cloud);
    } else if (code >= 95) {                                            // thunderstorm
        tft.fillTriangle(cx + 2 * s, y + 3 * s, cx - 2 * s, below + 2 * s, cx + s, below + 2 * s, sun);
        tft.fillTriangle(cx - s, below + s, cx + 3 * s, below + s, cx - s, below + 5 * s, sun);
    } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) { // snow
        for (int i = -1; i <= 1; i++) tft.fillCircle(cx + s + i * 5 * s, below + (i ? 0 : 2 * s), s, c.text);
    } else {                                                            // rain
        for (int i = -1; i <= 1; i++)
            for (int t = 0; t < s; t++) tft.drawLine(cx + s + i * 5 * s + t, below - s, cx + i * 5 * s + t, below + 3 * s, wet);
    }
}

} // namespace Widgets
