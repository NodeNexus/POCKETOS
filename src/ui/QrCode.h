#pragma once
// QrCode.h: makes the QR code that lets a phone join the setup hotspot with its camera.
//
// Only what PocketOS needs: version 3 (29 x 29 squares), error correction level L, up to 53 letters.

#include <Arduino.h>

class QrCode {
public:
    static constexpr int SIZE = 29;

    bool encode(const char* text);      // false when the text is too long
    bool dark(int x, int y) const { return _dark[y] >> x & 1; }

private:
    static constexpr int DATA = 55, ECC = 15;       // bytes in a version 3-L code

    void set(int x, int y, bool dark);              // a square that belongs to the fixed pattern
    void drawFixedPattern();
    void drawBytes(const uint8_t* bytes, int count);

    uint32_t _dark[SIZE];               // one bit per square
    uint32_t _fixed[SIZE];              // squares that carry no data
};
