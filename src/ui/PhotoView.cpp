#include "src/ui/PhotoView.h"
#include "src/board_config.h"
#include "src/core/DisplayManager.h"
#include "src/core/StorageManager.h"
#include <TJpg_Decoder.h>

// The decoder can shrink a photo to 1/2, 1/4 or 1/8. `from` is the size after that step, `to` the
// size on the screen.
static int32_t fromW, fromH, toW, toH, left, top;

static int32_t divideUp(int32_t a, int32_t b) { return (a + b - 1) / b; }

// Gets the photo block by block and keeps the pixels that land on the screen.
static bool onBlock(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* data) {
    const int32_t x0 = divideUp(x * toW, fromW), x1 = min(toW, divideUp((x + w) * toW, fromW));
    const int32_t y0 = divideUp(y * toH, fromH), y1 = min(toH, divideUp((y + h) * toH, fromH));
    uint16_t line[SCREEN_WIDTH];
    for (int32_t outY = y0; outY < y1; outY++) {
        const uint16_t* source = data + (outY * fromH / toH - y) * w;
        for (int32_t outX = x0; outX < x1; outX++) line[outX - x0] = source[outX * fromW / toW - x];
        if (x1 > x0) DisplayManager::instance().drawImage(left + x0, top + outY, x1 - x0, 1, line);
    }
    return true;
}

bool drawPhoto(const char* path) {
    DisplayManager::instance().canvas().fillScreen(TFT_BLACK);
    uint16_t w = 0, h = 0;
    if (!StorageManager::instance().fileExists(path)) return false;
    if (TJpgDec.getSdJpgSize(&w, &h, path) != JDR_OK || !w || !h) return false;

    toW = min<int32_t>(w, SCREEN_WIDTH);
    toH = max<int32_t>(1, toW * h / w);
    if (toH > SCREEN_HEIGHT) {
        toH = SCREEN_HEIGHT;
        toW = max<int32_t>(1, toH * w / h);
    }
    uint8_t shrink = 1;
    while (shrink < 8 && w / (shrink * 2) >= toW && h / (shrink * 2) >= toH) shrink *= 2;
    fromW = w / shrink;
    fromH = h / shrink;
    left  = (SCREEN_WIDTH - toW) / 2;
    top   = (SCREEN_HEIGHT - toH) / 2;

    TJpgDec.setJpgScale(shrink);
    TJpgDec.setSwapBytes(true);         // the canvas keeps its pixels in the byte order of the display
    TJpgDec.setCallback(onBlock);
    return TJpgDec.drawSdJpg(0, 0, path) == JDR_OK;
}

bool isPhoto(const char* name) {
    String lower(name);
    lower.toLowerCase();
    return lower.endsWith(".jpg") || lower.endsWith(".jpeg");
}
