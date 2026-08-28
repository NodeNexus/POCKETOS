# Wiring

The pins are set in two files. Change them there if you wire it differently.

| File | What is in it |
|---|---|
| [tft_setup.h](../tft_setup.h) | display and the shared SPI wires |
| [src/board_config.h](../src/board_config.h) | buttons, backlight, CS of the SD card |

`test_display/` has its own copy of `tft_setup.h`, because the display library looks for it next to the sketch. The tests fail when the two copies differ.

## Display

1.44", 128 × 128, ST7735S. The names on the boards vary.

| Display | ESP32-S3-Zero |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL, SCK or CLK | 12 |
| SDA, DIN or MOSI | 11 |
| RES or RST | 8 |
| DC, A0 or RS | 9 |
| CS | 10 |
| BL, BLK or LED | 7 |

PocketOS dims the backlight on pin 7. If you do not need that, connect it to 3V3.

## SD card

| SD module | ESP32-S3-Zero |
|---|---|
| VCC | 5V for a module with a voltage regulator, 3V3 for one without |
| GND | GND |
| SCK or CLK | 12, together with the display |
| MOSI or DI | 11, together with the display |
| MISO or DO | 13 |
| CS | 6 |

The regulator is a small black part with three legs on one side and a wide tab on the other. With only 3.3 V in front of it, too little is left for the card.

Format the card as FAT32. Cards above 32 GB often come as exFAT, which the board cannot read.

## Buttons

Each button connects its pin to GND while it is pressed. Resistors are not needed.

| Button | ESP32-S3-Zero |
|---|---|
| UP | 1 |
| SELECT | 2 |
| DOWN | 3 |

## Other pins

Pins 19 and 20 are the USB port, 26 to 32 belong to the flash chip, and 33 to 37 to the extra memory of some modules. Pin 0 is the BOOT button and pin 21 the coloured LED. Pins 4 and 5 are free for your own additions.

## When something is wrong

Upload `test_display/test_display.ino` first. It should show a white frame along all four edges, a red, a green and a blue square, and the size of the SD card. The name of a button lights up while you press it.

| What you see | What to do |
|---|---|
| White screen | Check RST, DC and CS. If they are right, open the Serial Monitor at 115200 baud. A board that starts again and again has a wrong line in `tft_setup.h`: `USE_FSPI_PORT` must be there. |
| Dark screen | Check the backlight wire, then the supply. |
| Coloured dots along an edge, or the frame is cut off | Your panel starts at another dot. Replace `ST7735_GREENTAB3` by `ST7735_GREENTAB2` or `ST7735_GREENTAB128` in `tft_setup.h`. |
| Red and blue swapped | Add `#define TFT_RGB_ORDER TFT_RGB` to `tft_setup.h`. |
| Picture breaks up now and then | Use shorter wires, or lower `SPI_FREQUENCY`. |
| "No SD card" | Check the supply of the module as described above, the MISO wire, and that the card is FAT32. |
| A button does nothing, or acts without a press | It must connect its pin to GND. Buttons with four legs have two legs that are always connected; use two legs that face each other diagonally. |
