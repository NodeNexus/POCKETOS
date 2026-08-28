#include "src/ui/QrCode.h"
#include <string.h>

// Multiplication in the number field that QR codes use, GF(256) with the polynomial 0x11D.
static uint8_t multiply(uint8_t a, uint8_t b) {
    uint8_t product = 0;
    for (; b; b >>= 1) {
        if (b & 1) product ^= a;
        a = (a << 1) ^ (a & 0x80 ? 0x1D : 0);
    }
    return product;
}

bool QrCode::encode(const char* text) {
    const int length = strlen(text);
    if (length > DATA - 2) return false;

    // 4 bits "plain bytes", 8 bits length, the text, 4 zero bits, then filler bytes.
    uint8_t bytes[DATA + ECC] = {};
    bytes[0] = 0x40 | length >> 4;
    bytes[1] = length << 4;
    for (int i = 0; i < length; i++) {
        bytes[i + 1] |= (uint8_t)text[i] >> 4;
        bytes[i + 2]  = (uint8_t)text[i] << 4;
    }
    for (int i = length + 2, n = 0; i < DATA; i++, n++) bytes[i] = n % 2 ? 0x11 : 0xEC;

    // 15 check bytes (Reed-Solomon), so a scratched code still reads.
    uint8_t generator[ECC] = {};
    generator[ECC - 1] = 1;
    uint8_t root = 1;
    for (int i = 0; i < ECC; i++) {
        for (int j = 0; j < ECC; j++) {
            generator[j] = multiply(generator[j], root);
            if (j + 1 < ECC) generator[j] ^= generator[j + 1];
        }
        root = multiply(root, 2);
    }
    uint8_t* check = bytes + DATA;
    for (int i = 0; i < DATA; i++) {
        const uint8_t factor = bytes[i] ^ check[0];
        memmove(check, check + 1, ECC - 1);
        check[ECC - 1] = 0;
        for (int j = 0; j < ECC; j++) check[j] ^= multiply(generator[j], factor);
    }

    memset(_dark, 0, sizeof(_dark));
    memset(_fixed, 0, sizeof(_fixed));
    drawFixedPattern();
    drawBytes(bytes, DATA + ECC);
    return true;
}

void QrCode::set(int x, int y, bool dark) {
    if (x < 0 || y < 0 || x >= SIZE || y >= SIZE) return;
    _fixed[y] |= 1UL << x;
    if (dark) _dark[y] |= 1UL << x;
    else _dark[y] &= ~(1UL << x);
}

void QrCode::drawFixedPattern() {
    for (int i = 0; i < SIZE; i++) {                // dotted lines
        set(6, i, i % 2 == 0);
        set(i, 6, i % 2 == 0);
    }
    const int corners[3][2] = { { 3, 3 }, { SIZE - 4, 3 }, { 3, SIZE - 4 } };
    for (auto& corner : corners) {                  // the three big squares
        for (int dy = -4; dy <= 4; dy++)
            for (int dx = -4; dx <= 4; dx++) {
                const int ring = max(abs(dx), abs(dy));
                set(corner[0] + dx, corner[1] + dy, ring != 2 && ring != 4);
            }
    }
    for (int dy = -2; dy <= 2; dy++)                // the small square
        for (int dx = -2; dx <= 2; dx++) set(22 + dx, 22 + dy, max(abs(dx), abs(dy)) != 1);

    const uint16_t format = 0x77C4;                 // "level L, mask 0", as the standard writes it
    for (int i = 0; i < 15; i++) {
        const bool bit = format >> i & 1;
        if (i < 6) set(8, i, bit);
        else if (i < 8) set(8, i + 1, bit);
        else if (i == 8) set(7, 8, bit);
        else set(14 - i, 8, bit);
        if (i < 8) set(SIZE - 1 - i, 8, bit);
        else set(8, SIZE - 15 + i, bit);
    }
    set(8, SIZE - 8, true);
}

// The data runs in a zigzag, two columns at a time, from the bottom right corner.
void QrCode::drawBytes(const uint8_t* bytes, int count) {
    int bit = 0;
    for (int right = SIZE - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;                  // that column is a dotted line
        const bool up = ((right + 1) & 2) == 0;
        for (int step = 0; step < SIZE; step++) {
            const int y = up ? SIZE - 1 - step : step;
            for (int x = right; x > right - 2; x--) {
                if (_fixed[y] >> x & 1) continue;
                bool dark = bit < count * 8 && (bytes[bit >> 3] >> (7 - (bit & 7)) & 1);
                bit++;
                if ((x + y) % 2 == 0) dark = !dark;             // mask 0
                if (dark) _dark[y] |= 1UL << x;
            }
        }
    }
}
