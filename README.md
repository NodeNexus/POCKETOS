# PocketOS

A small operating system for a handheld that you can build yourself: an ESP32-S3 board, a 128 × 128 display and three buttons.

**[Try it in your browser](https://nodenexus.github.io/POCKETOS/)**. The page runs the real firmware, so you can press its buttons before you buy a single part.

![Twelve screens of PocketOS: home, weather, a photo, a Raspberry Pi monitor, four games, clock, calculator, pet and the code for the phone setup](docs/screens.png)

## Apps

| App | What it does |
|---|---|
| Games | Snake, Pong, Breakout and 2048, each with a best score |
| Weather | Now and the next three days for your city, from [open-meteo.com](https://open-meteo.com), without an account |
| Tools | Clock, stopwatch, timer and calculator. Stopwatch and timer go on while you use other apps |
| Files | Walks through the SD card, reads text files and shows photos |
| Network | Your connection, its signal over the last minute, and the networks around you |
| Photos | JPG photos from the SD card, one by one or as a slideshow |
| Pet | Wants food, fun and sleep, and gets hungry while you are away |
| Monitor | Processor, memory and temperature of a Raspberry Pi in your network |
| Setup | Brightness, three colour themes, screen timeout, Wi-Fi and storage |

UP and DOWN move, SELECT opens. **Hold SELECT for a second to go back**, or two seconds to go home.

## Parts

| Part | Notes |
|---|---|
| Waveshare ESP32-S3-Zero | other ESP32-S3 boards work too, with their own pins |
| 1.44" display, 128 × 128, ST7735S, SPI | |
| 3 push buttons | |
| SPI microSD module and a card formatted as FAT32 | only for photos, files and the pet's memory; everything else works without it |

## Wiring

| ESP32-S3-Zero | Display | SD card | Buttons |
|---|---|---|---|
| 11 | SDA (MOSI) | MOSI | |
| 12 | SCL (SCK) | SCK | |
| 13 | | MISO | |
| 10 | CS | | |
| 9 | DC (A0) | | |
| 8 | RST | | |
| 7 | BL (LED) | | |
| 6 | | CS | |
| 1, 2, 3 | | | UP, SELECT, DOWN, each to GND |
| 3V3 | VCC | see below | |
| GND | GND | GND | other side of every button |

Check the supply of your SD module: the common one with a voltage regulator needs 5 V at VCC, a plain one needs 3.3 V. [docs/WIRING.md](docs/WIRING.md) has the details and help for white screens and wrong colours.

## Put it on the board

1. Install the [Arduino IDE](https://www.arduino.cc/en/software). Under **File > Preferences**, add this address to the additional boards manager URLs, then install **esp32 by Espressif Systems** in the Boards Manager:

   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. Install **TFT_eSPI**, **TJpg_Decoder** and **ArduinoJson** in the Library Manager. You do not have to edit any library: the display settings are in [tft_setup.h](tft_setup.h) in this folder.
3. Get the code. If you download it as a ZIP, rename the folder from `POCKETOS-main` to `POCKETOS`, because the Arduino IDE wants the folder to have the name of the sketch.

   ```bash
   git clone https://github.com/NodeNexus/POCKETOS.git
   ```

4. Open `POCKETOS.ino`, choose **Tools > Board > esp32 > Waveshare ESP32-S3-Zero** and your port, and upload. If there is no port, hold BOOT on the board while you plug it in.

Not sure about your wiring? Upload `test_display/test_display.ino` first. It checks the display, the buttons and the SD card one by one.

## First start

Open **Weather** and press SELECT. PocketOS opens its own Wi-Fi and shows a code. Scan it with your phone, choose your network, type its password and your city, and save. Weather and clock start by themselves.

Photos go into `/PocketOS/photos` on the SD card. PocketOS creates the folder.

**Monitor** needs a small helper on the Raspberry Pi. Copy [tools/pi_status.py](tools/pi_status.py) there and start it:

```bash
python3 pi_status.py
```

Then enter the address of the Pi in the phone setup, for example `192.168.1.50:5000`. The helper only reads four values, but everyone in your network can see them.

## Write your own app

An app is one class with a `render()` and a `handleInput()` function, and its icon is drawn with characters in the source code. [docs/APPLICATIONS.md](docs/APPLICATIONS.md) builds one step by step, and the simulator lets you try it without a board:

```bash
pip install ziglang==0.17.1        # the C++ compiler
node simulator/build.mjs
python -m http.server -d simulator 8000
```

Open http://localhost:8000. The simulator compiles the same source files and libraries as the board does, and imitates the chips around them. [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) explains how it all fits together.

## Tests

```bash
cd simulator && node --test
```

The tests press the buttons and read the screen like a person: they set up Wi-Fi with a pretend phone, open files, check 18 sums on the calculator, eat 25 apples in Snake, win Pong, clear a wall in Breakout and play 2048 by the rules. GitHub runs them after every change and also compiles the firmware for the board.

## Good to know

- Version 0.2.0 compiles for the ESP32-S3-Zero and passes all tests in the simulator. It has not run on the real board yet, so [tell me](https://github.com/NodeNexus/POCKETOS/issues) if something looks different on yours.
- The Wi-Fi password is stored on the board without encryption. **Setup > Wi-Fi > Forget network** removes it.
- Photos saved as "progressive" JPG cannot be shown. Save them as normal JPG.
- There is no sound and no battery indicator.

## License

[MIT](LICENSE)
