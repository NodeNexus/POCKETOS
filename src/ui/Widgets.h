#pragma once
// Widgets.h: small drawing helpers that several screens share. None of them keeps any state.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/board_config.h"
#include "src/ui/Theme.h"

namespace Widgets {

    // Clears the area below the status bar and draws the title bar of an app.
    void drawHeader(TFT_eSPI& tft, const char* title);

    // Text in the middle of the screen, in the colour set before.
    void drawCentered(TFT_eSPI& tft, const String& text, int16_t y, uint8_t font);

    // Several lines of the small font in the middle of the screen, separated by '\n'.
    void drawMessage(TFT_eSPI& tft, const char* text, uint16_t color);

    // A bar that is `percent` full.
    void drawBar(TFT_eSPI& tft, int16_t x, int16_t y, int16_t w, int16_t h, int percent, uint16_t color);

    void drawScrollbar(TFT_eSPI& tft, int16_t x, int16_t y, int16_t h, int total, int visible, int offset);

    // Four bars, `strength` of them lit. 15 x 9 pixels.
    void drawSignalBars(TFT_eSPI& tft, int16_t x, int16_t y, uint8_t strength, uint16_t color, uint16_t dim);

    // Lines of a small chart, oldest value on the left. Values run from `low` to `high`.
    void drawChart(TFT_eSPI& tft, int16_t x, int16_t y, int16_t w, int16_t h,
                   const int16_t* values, int count, int low, int high, uint16_t color);

    // Weather sign for a WMO code, about 20 x 18 pixels around (cx, cy); `scale` 2 doubles it.
    void drawWeather(TFT_eSPI& tft, int16_t cx, int16_t cy, int code, bool daylight, uint8_t scale);

} // namespace Widgets
