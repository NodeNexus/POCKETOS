#pragma once
// board_config.h: pins of the buttons, the backlight and the SD card.
// The display pins are in tft_setup.h, because the display library reads them from there.

// SD card. Its MOSI, SCK and MISO wires are the ones of the display.
#define PIN_SD_CS             6

// Each button connects its pin to GND while it is pressed. The chip's own pull-ups do the rest.
#define PIN_BUTTON_UP         1
#define PIN_BUTTON_SELECT     2
#define PIN_BUTTON_DOWN       3
#define BUTTON_ACTIVE_LOW     true

// Backlight, dimmed with PWM.
#define PIN_BACKLIGHT         7
#define BL_PWM_FREQ           1000   // Hz
#define BL_PWM_RESOLUTION     8      // bits, so the brightness goes from 0 to 255
#define BL_DEFAULT_BRIGHTNESS 180

// Screen layout
#define SCREEN_WIDTH          128
#define SCREEN_HEIGHT         128
#define STATUS_BAR_HEIGHT     12
#define CONTENT_HEIGHT        (SCREEN_HEIGHT - STATUS_BAR_HEIGHT)
#define HEADER_HEIGHT         18     // title bar of an app, below the status bar
#define BODY_TOP              (STATUS_BAR_HEIGHT + HEADER_HEIGHT + 1)
#define BODY_HEIGHT           (SCREEN_HEIGHT - BODY_TOP)
