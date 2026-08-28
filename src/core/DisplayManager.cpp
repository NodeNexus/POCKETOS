#include "src/core/DisplayManager.h"
#include "src/debug.h"

static constexpr size_t FRAME_BYTES = SCREEN_WIDTH * SCREEN_HEIGHT * sizeof(uint16_t);
static constexpr int    SLIDE_STEPS = 5;

DisplayManager& DisplayManager::instance() {
    static DisplayManager inst;
    return inst;
}

void DisplayManager::init() {
    ledcAttach(PIN_BACKLIGHT, BL_PWM_FREQ, BL_PWM_RESOLUTION);
    applyBrightness(0);                 // dark until there is something to see

    _tft.init();
    _tft.fillScreen(TFT_BLACK);

    _canvas.setColorDepth(16);
    _canvas.setAttribute(PSRAM_ENABLE, false);   // the chip's own memory is faster
    _canvas.createSprite(SCREEN_WIDTH, SCREEN_HEIGHT);
    _shown = (uint16_t*)calloc(1, FRAME_BYTES);
    if (!_canvas.created() || !_shown) {
        _canvas.deleteSprite();
        LOG_ERROR("No memory for the picture. Drawing straight to the display, which flickers.");
    }
}

TFT_eSPI& DisplayManager::canvas() {
    if (_canvas.created()) return _canvas;
    return _tft;
}

uint16_t* DisplayManager::pixels() {
    return _canvas.created() ? (uint16_t*)_canvas.getPointer() : nullptr;
}

void DisplayManager::present() {
    const uint16_t* now = pixels();
    if (!now) return;
    if (_slide) slideIn(now);
    else sendChanges(now);
    _slide = 0;
    memcpy(_shown, now, FRAME_BYTES);
}

// Rows that changed one after another are sent together as one rectangle.
void DisplayManager::sendChanges(const uint16_t* now) {
    int16_t top = -1, left = SCREEN_WIDTH, right = -1;
    for (int16_t y = 0; y <= SCREEN_HEIGHT; y++) {
        const uint16_t* fresh = now + y * SCREEN_WIDTH;
        const uint16_t* old   = _shown + y * SCREEN_WIDTH;
        bool changed = y < SCREEN_HEIGHT && memcmp(fresh, old, SCREEN_WIDTH * sizeof(uint16_t)) != 0;
        if (changed) {
            int16_t a = 0, b = SCREEN_WIDTH - 1;
            while (fresh[a] == old[a]) a++;
            while (fresh[b] == old[b]) b--;
            if (top < 0) top = y;
            if (a < left) left = a;
            if (b > right) right = b;
        } else if (top >= 0) {
            _canvas.pushSprite(left, top, left, top, right - left + 1, y - top);
            top = -1; left = SCREEN_WIDTH; right = -1;
        }
    }
}

void DisplayManager::slideIn(const uint16_t* now) {
    uint16_t line[SCREEN_WIDTH];
    for (int step = 1; step <= SLIDE_STEPS; step++) {
        const int16_t in  = SCREEN_WIDTH * step / SLIDE_STEPS;   // width of the new screen so far
        const int16_t out = SCREEN_WIDTH - in;
        for (int16_t y = 0; y < SCREEN_HEIGHT; y++) {
            const uint16_t* fresh = now + y * SCREEN_WIDTH;
            const uint16_t* old   = _shown + y * SCREEN_WIDTH;
            if (_slide > 0) {
                memcpy(line, old + in, out * sizeof(uint16_t));
                memcpy(line + out, fresh, in * sizeof(uint16_t));
            } else {
                memcpy(line, fresh + out, in * sizeof(uint16_t));
                memcpy(line + in, old, out * sizeof(uint16_t));
            }
            _tft.pushImage(0, y, SCREEN_WIDTH, 1, line);
        }
        delay(1);
    }
}

void DisplayManager::drawImage(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* data) {
    // pushImage() is not virtual, so the right class has to be named here.
    if (_canvas.created()) _canvas.pushImage(x, y, w, h, data);
    else _tft.pushImage(x, y, w, h, data);
}

void DisplayManager::setRotation(uint8_t quarterTurns) {
    _tft.setRotation(quarterTurns);
    if (!_shown) return;
    _tft.fillScreen(TFT_BLACK);
    memset(_shown, 0, FRAME_BYTES);     // everything has to be sent again
}

// ---- Backlight -------------------------------------------------------------

void DisplayManager::update() {
    if (!_fading) return;
    const uint32_t elapsed = millis() - _fadeStart;
    if (elapsed >= _fadeMs) {
        _fading = false;
        applyBrightness(_brightness = _fadeTo);
        return;
    }
    applyBrightness(_fadeFrom + ((int32_t)_fadeTo - _fadeFrom) * (int32_t)elapsed / _fadeMs);
}

void DisplayManager::setBrightness(uint8_t value) {
    _fading = false;
    applyBrightness(_brightness = value);
}

void DisplayManager::fadeTo(uint8_t value, uint16_t durationMs) {
    _fadeFrom  = _brightness;
    _fadeTo    = value;
    _fadeStart = millis();
    _fadeMs    = durationMs ? durationMs : 1;
    _fading    = true;
}

void DisplayManager::setBacklightOn(bool on) {
    _fading = false;
    applyBrightness(on ? _brightness : 0);
}

void DisplayManager::applyBrightness(uint8_t value) {
    ledcWrite(PIN_BACKLIGHT, value);
}
