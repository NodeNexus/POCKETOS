// tft_setup.h: how the display is wired and which kind of panel it is.
//
// The TFT_eSPI library reads this file from the sketch folder by itself, so nothing inside the
// library has to be changed. Keep the file next to the .ino file and keep its name.
#pragma once
#define USER_SETUP_INFO "PocketOS"

// The 1.44" 128x128 panel with an ST7735S chip.
// Coloured dots along one edge? Try ST7735_GREENTAB2 or ST7735_GREENTAB128 instead.
// Red and blue swapped? Add: #define TFT_RGB_ORDER TFT_RGB
#define ST7735_DRIVER
#define ST7735_GREENTAB3
#define TFT_WIDTH  128
#define TFT_HEIGHT 128

// Pins. The SD card shares MOSI, SCLK and MISO with the display.
#define TFT_MOSI 11   // SDA on the display
#define TFT_SCLK 12   // SCL on the display
#define TFT_MISO 13   // only the SD card uses this one
#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST   8

// Needed on the ESP32-S3. Without it the library uses a wrong address for the SPI hardware, and the
// board restarts before it has drawn anything: the screen stays white.
#define USE_FSPI_PORT

// 10 MHz works with loose jumper wires. With short wires 27000000 is faster.
#define SPI_FREQUENCY 10000000

// There is no touch panel. Without this line the library warns about that in every file.
#define DISABLE_ALL_LIBRARY_WARNINGS

#define LOAD_GLCD    // 8 pixels high
#define LOAD_FONT2   // 16 pixels high
#define LOAD_FONT4   // 26 pixels high
#define LOAD_FONT6   // 48 pixels high, digits only
