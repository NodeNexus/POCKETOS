# Write your own app

This builds a small app that rolls a die. You need no board for it: the simulator runs the same code.

## 1. The class

Make a folder `src/apps/dice` with two files. `DiceApp.h`:

```cpp
#pragma once
#include "src/apps/App.h"

class DiceApp : public App {
public:
    const AppInfo& getInfo() const override { return _info; }
    void render(TFT_eSPI& tft) override;
    void handleInput(AppEvent event) override;

private:
    int _value = 1;
    static const AppInfo _info;
};
```

`DiceApp.cpp`:

```cpp
#include "src/apps/dice/DiceApp.h"
#include "src/apps/AppIcons.h"
#include "src/ui/StatusBar.h"
#include "src/ui/Theme.h"
#include "src/ui/Widgets.h"

static Icon ICON_DICE = {
    "....................",
    "....................",
    "...##############...",
    "..#..............#..",
    "..#..##......##..#..",
    "..#..##......##..#..",
    "..#..............#..",
    "..#..............#..",
    "..#......##......#..",
    "..#......##......#..",
    "..#..............#..",
    "..#..............#..",
    "..#..##......##..#..",
    "..#..##......##..#..",
    "..#..............#..",
    "...##############...",
    "....................",
    "....................",
};

const AppInfo DiceApp::_info = { "Dice", ICON_DICE };

void DiceApp::handleInput(AppEvent event) {
    if (event == AppEvent::BTN_SELECT_SHORT) _value = random(1, 7);
}

void DiceApp::render(TFT_eSPI& tft) {
    const ThemeColors& c = Theme::instance().colors();
    StatusBar::render(tft);
    Widgets::drawHeader(tft, "Dice");              // also clears the rest of the screen
    tft.setTextColor(c.text);
    Widgets::drawCentered(tft, String(_value), 48, 6);
    tft.setTextColor(c.textMuted);
    Widgets::drawCentered(tft, "SELECT rolls", 112, 1);
}
```

The icon is 20 characters wide and 18 lines high. Every `#` is a dot. The name may have 7 letters.

## 2. Add it to the home screen

In `POCKETOS.ino`, include the header next to the others and create the app:

```cpp
#include "src/apps/dice/DiceApp.h"

static DiceApp     diceApp;
```

Then put `(App*)&diceApp` at the end of the list in `setup()` that ends with `launcher.registerApp(app)`. The home screen has nine places and scrolls when there are more.

## 3. Try it

```bash
pip install ziglang==0.17.1
node simulator/build.mjs
python -m http.server -d simulator 8000
```

Open http://localhost:8000 and find the die below the other apps. When you like it, upload the sketch to the board as usual.

## What an app can do

Only `getInfo()` and `render()` are required.

| Function | When it is called | What for |
|---|---|---|
| `onEnter()` | the app opens | start from the beginning |
| `update(deltaMs)` | in every loop while it is open | movement, answers from the network |
| `render(tft)` | about 30 times a second | draw the whole screen; only changes are sent to the display |
| `handleInput(event)` | after a button press | see below |
| `background()` | in every loop, also while it is closed | things that go on, like the timer |
| `onExit()` | the app closes | save |
| `handlesBack()` | when SELECT is held | return true on an inner page, and handle `BTN_SELECT_LONG` yourself |
| `keepsScreenOn()` | in every loop | return true during a game |

Set `requestExit = true` to close the app from inside.

Never use `delay()` in an app. The buttons and the clock stand still while you wait. Compare `millis()` with an earlier value instead.

## Buttons

| Event | Meaning |
|---|---|
| `isUp(event)`, `isDown(event)` | pressed, or repeated while the button stays down |
| `BTN_SELECT_SHORT` | open, confirm |
| `BTN_SELECT_LONG` | back; arrives only when `handlesBack()` returns true |

Holding SELECT for two seconds always leads home. No app can stop that.

## Building blocks

| Header | What it gives you |
|---|---|
| `src/ui/Widgets.h` | title bar, centred text, messages, bars, a small chart |
| `src/ui/Menu.h` | a scrolling list with names and values |
| `src/ui/Dialog.h` | a yes-or-no question |
| `src/ui/Theme.h` | the colours of the chosen theme; use these instead of fixed ones |
| `src/core/StorageManager.h` | `readFile`, `writeFile` and `listDir` on the SD card |
| `src/core/HttpFetch.h` | reads a web address in the background |
| `src/core/NotificationManager.h` | short messages: `NotificationManager::instance().push("Saved")`, up to 19 letters |
| `src/core/TimeManager.h` | time and date |

`MonitorApp` is a good example of an app that uses the network, and `PetApp` of one that saves something.

## Sizes

The screen has 128 × 128 dots. The status bar takes the first 12 rows and the title bar the next 18, so your content starts at `BODY_TOP`. A line of the small font holds 21 letters. The Serial Monitor tells you when a centred text is wider than the screen.

## Test it

The tests in `simulator/test` press buttons and read text off the screen. One for the die:

```js
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { down, expectText, select, shows, start } from './helpers.mjs';

test('the die shows a number from 1 to 6', async () => {
  const device = await start();
  down(device, 9);                       // the tenth app
  select(device);
  expectText(device, 'Dice', 'SELECT rolls');
  for (let i = 0; i < 20; i++) {
    select(device);
    assert.ok([1, 2, 3, 4, 5, 6].some(n => shows(device, String(n), 6)));
  }
});
```

Save it as `simulator/test/dice.test.mjs` and run `node --test` inside `simulator`.
