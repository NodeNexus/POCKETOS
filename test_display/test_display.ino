// test_display: checks the wiring before PocketOS goes on the board. It needs only the TFT_eSPI library.
//
//   Display   a white frame that touches all four edges, and three squares: red, green, blue
//   Buttons   the name of a button lights up while you press it
//   SD card   its size, or "no card"
//
// tft_setup.h is a copy of the file next to POCKETOS.ino. After a change there, copy it again.

#include <SD.h>
#include <TFT_eSPI.h>

#define PIN_BACKLIGHT     7
#define PIN_SD_CS         6
#define PIN_BUTTON_UP     1
#define PIN_BUTTON_SELECT 2
#define PIN_BUTTON_DOWN   3

struct Button { const char* name; uint8_t pin; int16_t x; };
static const Button BUTTONS[] = { { "UP", PIN_BUTTON_UP, 24 }, { "SELECT", PIN_BUTTON_SELECT, 64 }, { "DOWN", PIN_BUTTON_DOWN, 104 } };

static TFT_eSPI tft;

void setup() {
    Serial.begin(115200);
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_SD_CS, HIGH);              // the card must stay quiet while the display is set up
    pinMode(PIN_BACKLIGHT, OUTPUT);
    digitalWrite(PIN_BACKLIGHT, HIGH);
    for (const Button& button : BUTTONS) pinMode(button.pin, INPUT_PULLUP);

    tft.init();
    tft.fillScreen(TFT_BLACK);
    tft.drawRect(0, 0, 128, 128, TFT_WHITE);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("PocketOS test", 64, 8, 2);

    const struct { const char* name; uint16_t color; int16_t x; } squares[] = { { "red", TFT_RED, 24 }, { "green", TFT_GREEN, 64 }, { "blue", TFT_BLUE, 104 } };
    for (const auto& square : squares) {
        tft.fillRect(square.x - 14, 30, 28, 20, square.color);
        tft.drawString(square.name, square.x, 54, 1);
    }

    const bool card = SD.begin(PIN_SD_CS, TFT_eSPI::getSPIinstance());
    const String text = card ? "SD card: " + String((uint32_t)(SD.cardSize() / 1048576)) + " MB" : String("SD card: no card");
    tft.drawString(text, 64, 106, 1);
    Serial.println(text);
}

void loop() {
    static int shown[] = { -1, -1, -1 };
    for (int i = 0; i < 3; i++) {
        const int pressed = digitalRead(BUTTONS[i].pin) == LOW;
        if (pressed == shown[i]) continue;
        shown[i] = pressed;
        tft.setTextColor(pressed ? TFT_BLACK : TFT_WHITE, pressed ? TFT_YELLOW : TFT_BLACK);
        tft.drawString(BUTTONS[i].name, BUTTONS[i].x, 80, 1);
        if (pressed) Serial.println(BUTTONS[i].name);
    }
    delay(10);
}
