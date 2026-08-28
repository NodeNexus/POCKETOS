# How PocketOS works

```mermaid
flowchart LR
    buttons([Buttons]) --> input[InputManager]
    input --> apps[AppManager]
    apps -->|events| app[The open app]
    app -->|draws on| canvas[Canvas in memory]
    canvas -->|only what changed| display([Display])
    app --> services[Settings, storage, weather, time, network]
```

## The main loop

`POCKETOS.ino` starts everything and then repeats one short loop. Nothing in it waits:

1. read the buttons
2. wake or dim the screen
3. give button presses to the open app and call its `update()`
4. give every app its `background()` call, so the timer goes on while you do something else
5. keep Wi-Fi connected
6. about 30 times a second: let the open app draw, put messages on top, send the result to the display
7. every 30 seconds: save the settings if they changed

Web requests take too long for this. `HttpFetch` runs them in a task of their own, and the app picks up the answer in a later loop.

## Folders

| Folder | Content |
|---|---|
| `src/core` | services: display, buttons, power, settings, storage, Wi-Fi, time, weather, messages |
| `src/ui` | things several screens share: theme, menu, dialog, status bar, home screen, QR code, photos |
| `src/apps` | the apps, one folder each |
| `simulator` | runs the firmware without a board, and the tests |
| `test_display` | a separate small sketch that checks the wiring |
| `tools` | the helper for the Raspberry Pi |

Every service is one object for the whole program. You reach it with `instance()`, for example `SettingsManager::instance()`.

## Drawing without flicker

Apps never draw on the display itself. They draw the whole screen on a picture in memory, the canvas. `DisplayManager::present()` compares it with the picture that is on the display and sends only the rows and columns that differ. Two pictures of 128 × 128 dots take 64 KB, which the ESP32-S3 has to spare.

An app can therefore redraw everything in every `render()`. A clock that changes one digit still sends only that digit.

## Buttons

`InputManager` filters the bouncing of the contacts and turns each press into events: short, long (0.8 s), very long (2 s), and repeated events while UP or DOWN stays pressed.

Holding SELECT means "back". `AppManager` closes the app then, unless the app says with `handlesBack()` that it shows an inner page. In that case the app gets the event and goes one step back itself. Holding SELECT for two seconds always leads to the home screen.

The press that wakes a dark screen does nothing else.

## Wi-Fi and the phone setup

A name and a password are hard to type with three buttons, so a phone does it. `SetupPortal` opens a hotspot with a new password each time, shows it as a QR code, and serves one page. All requests for other addresses lead to that page, which is why most phones open it by themselves.

| Request | Answer |
|---|---|
| `GET /` | the page |
| `GET /api/state` | saved values and the networks around |
| `POST /api/save` | checks and saves the form; the hotspot closes afterwards |

`SysNetworkManager` then connects and tries again every 30 seconds when the connection is lost. The clock is set over the internet, and the weather service tells how far your city is from UTC.

## Where things are saved

| Place | Content |
|---|---|
| Flash memory of the chip | settings, Wi-Fi password, best scores |
| SD card, `/PocketOS/saves` | the pet; without a card it goes into the flash too |
| SD card, `/PocketOS/photos` | your photos |

Flash memory wears out, so settings are written only after a change, when you leave the page or at most every 30 seconds.

The card and the display share three wires. That is safe because both are used from the same loop: a file is read between two pictures, never during one.

## The simulator

`simulator/build.mjs` compiles the sketch and the three libraries for WebAssembly instead of for the ESP32. The files in `simulator/shims` have the names of the headers that the ESP32 package brings, such as `WiFi.h` and `SD.h`, and pass every call on to `board.cpp`. That file imitates the hardware: an ST7735S that understands the display commands, buttons, backlight, SD card, flash, Wi-Fi and a phone.

Time is simulated too. It goes on only when the firmware waits or sends something, so a test can let an hour pass in a moment, and the same test always gives the same result.

`device.js` is the way in, for the web page and for the tests:

```js
const device = await Device.create(wasm, { networks: [{ name: 'Home', password: 'secret123' }] });
device.run(3000);              // milliseconds
device.press('down');
device.screen();               // the picture as red, green, blue and alpha bytes
```

What it cannot show: colours and viewing angle of a real panel, bad contacts, a weak supply, or how much memory is left on the chip.
