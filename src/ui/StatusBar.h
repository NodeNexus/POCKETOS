#pragma once
// StatusBar.h: the top 12 pixels with the time, Wi-Fi and the SD card.

#include <TFT_eSPI.h>

namespace StatusBar {
    void render(TFT_eSPI& tft);
}
