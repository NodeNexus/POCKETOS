#pragma once
// DisplayManager.h: the screen and its backlight.
//
// Apps never draw on the display itself. They draw on a picture in memory (canvas()), and present()
// sends only the rows and columns that changed. This stops the flicker and keeps the slow SPI wire
// free. Two pictures of 128 x 128 pixels take 64 KB of the chip's memory.

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "src/board_config.h"

class DisplayManager {
public:
    static DisplayManager& instance();

    void init();
    void update();                      // moves a brightness fade on; call in every loop

    TFT_eSPI& canvas();                 // what apps draw on
    uint16_t* pixels();                 // the canvas as raw pixels, or nullptr if there was no memory
    void present();                     // shows the canvas

    // The next present() slides the new screen in: +1 from the right, -1 from the left.
    void slide(int8_t direction) { _slide = direction; }

    // Copies a block of a decoded photo onto the canvas.
    void drawImage(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* data);

    void setRotation(uint8_t quarterTurns);

    void setBrightness(uint8_t value);                      // 0 to 255, at once
    void fadeTo(uint8_t value, uint16_t durationMs);
    void setBacklightOn(bool on);

private:
    DisplayManager() : _canvas(&_tft) {}

    void applyBrightness(uint8_t value);
    void sendChanges(const uint16_t* now);
    void slideIn(const uint16_t* now);

    TFT_eSPI    _tft;
    TFT_eSprite _canvas;
    uint16_t*   _shown = nullptr;       // what the display shows at the moment
    int8_t      _slide = 0;

    uint8_t  _brightness = 0;
    bool     _fading     = false;
    uint8_t  _fadeFrom   = 0;
    uint8_t  _fadeTo     = 0;
    uint32_t _fadeStart  = 0;
    uint16_t _fadeMs     = 0;
};
