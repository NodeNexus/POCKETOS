import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { SCREEN } from '../device.js';
import { APPS, back, choose, chosenApp, down, expectText, find, home, open, pixel, select, shows, start, up, waitFor } from './helpers.mjs';

test('the light stays off until there is a picture', async () => {
  const device = await start({ film: true });
  const lit = device.frames.filter(frame => frame.backlight > 0);
  assert.ok(lit.length > 20);
  for (const { at, screen } of lit) {
    const colors = new Set(new Uint32Array(screen.buffer));
    assert.ok(colors.size < 40, `random memory was visible after ${at} ms`);
    assert.notEqual(new Uint32Array(screen.buffer)[0], 0xFFFFFFFF, `the empty white glass was visible after ${at} ms`);
  }
  // Every row and column of the glass is covered, also the outermost ones.
  assert.equal(new Set([[0, 0], [127, 0], [0, 127], [127, 127]].map(([x, y]) => new Uint32Array(lit[0].screen.buffer)[y * SCREEN + x])).size, 1);
});

test('it starts within five seconds and shows all nine apps', async () => {
  const device = await start();
  assert.ok(device.now < 5000, `${device.now} ms`);
  expectText(device, ...APPS);
  assert.equal(chosenApp(device), 'Games');
});

test('UP and DOWN go through the apps and around the end', async () => {
  const device = await start();
  for (const name of [...APPS.slice(1), APPS[0]]) { down(device); assert.equal(chosenApp(device), name); }
  up(device);
  assert.equal(chosenApp(device), APPS.at(-1));
});

test('without an SD card everything still opens', async () => {
  const device = await start({ card: false });
  expectText(device, 'No SD card');
  device.run(4000);
  for (const name of APPS) { open(device, name); home(device); }
  open(device, 'Files');
  expectText(device, 'No SD card.', 'Setup > Storage');
  home(device);

  // The card is found once someone puts it in and asks for it.
  device.setCard(true);
  device.writeFile('/hello.txt', 'Hello');
  open(device, 'Setup');
  choose(device, 'Storage');
  expectText(device, 'none');
  choose(device, 'Look for a card');
  expectText(device, 'SD card found', '8192 MB');
});

test('settings survive a restart', async () => {
  const first = await start();
  open(first, 'Setup');
  choose(first, 'Colours');
  choose(first, 'Light');
  expectText(first, 'in use');
  back(first);
  choose(first, 'Screen');
  choose(first, 'Brightness');
  expectText(first, '100 %');
  choose(first, 'Screen off');
  expectText(first, '5 min');
  home(first);
  const background = pixel(first, 0, 60);

  const second = await start({ flash: first.flash() });
  assert.equal(pixel(second, 0, 60), background, 'the light colours are still in use');
  assert.equal(second.backlight, 1);
  open(second, 'Setup');
  choose(second, 'Screen');
  expectText(second, '100 %', '5 min');
});

test('the picture turns in all four directions and always fills the glass', async () => {
  const device = await start();
  open(device, 'Setup');
  choose(device, 'Screen');
  const upright = new Uint32Array(device.screen().buffer);
  const title = () => shows(device, 'Screen', 2);
  assert.ok(title());
  for (let turns = 1; turns <= 4; turns++) {
    choose90(device);
    assert.equal(title(), turns % 4 === 0, `after ${turns} turns`);
    // No old picture is left over at the edges: the status bar colour covers one whole side.
    const now = new Uint32Array(device.screen().buffer);
    assert.ok(new Set(now).size <= new Set(upright).size + 1);
  }

  // The words are sideways now, so this goes by the number of presses.
  function choose90(device) {
    if (title()) return choose(device, 'Turn picture');
    select(device);
  }
});

test('"Reset all" asks first and then forgets everything', async () => {
  const device = await start();
  open(device, 'Setup');
  choose(device, 'Colours');
  choose(device, 'Cyber');
  const cyber = pixel(device, 0, 60);
  back(device);
  choose(device, 'About');
  expectText(device, '0.2.0', 'Free memory');
  select(device);
  expectText(device, 'Reset all?');
  select(device);                                           // "No" is chosen first
  assert.ok(!shows(device, 'Reset all?', 2));
  assert.equal(pixel(device, 0, 60), cyber);
  select(device);
  down(device);
  select(device);
  expectText(device, 'Settings reset');
  assert.notEqual(pixel(device, 0, 60), cyber);
});

test('no two parts of the board share a pin by accident', async () => {
  const read = name => readFile(new URL(`../../${name}`, import.meta.url), 'utf8');
  const text = await read('tft_setup.h') + await read('src/board_config.h');
  const pins = [...text.matchAll(/^#define ((?:TFT|PIN)_\w+)\s+(\d+)\b/gm)].filter(([, name]) => !/WIDTH|HEIGHT/.test(name));
  assert.equal(pins.length, 11);
  const used = new Map();
  for (const [, name, pin] of pins) {
    assert.ok(!used.has(pin), `${name} and ${used.get(pin)} both use pin ${pin}`);
    used.set(pin, name);
    // 19 and 20 are USB, 26 to 32 belong to the flash chip, 33 to 37 to the PSRAM of some modules.
    assert.ok(+pin < 19 || +pin === 21 || +pin > 37, `${name} uses pin ${pin}, which is not free`);
  }
});

test('the display test uses the wiring of PocketOS', async () => {
  const read = name => readFile(new URL(`../../${name}`, import.meta.url), 'utf8');
  assert.equal(await read('test_display/tft_setup.h'), await read('tft_setup.h'), 'copy tft_setup.h into test_display');
  const sketch = await read('test_display/test_display.ino'), board = await read('src/board_config.h');
  for (const name of ['PIN_SD_CS', 'PIN_BUTTON_UP', 'PIN_BUTTON_SELECT', 'PIN_BUTTON_DOWN', 'PIN_BACKLIGHT']) {
    const pin = text => text.match(new RegExp(`#define ${name}\\s+(\\d+)`))?.[1];
    assert.ok(pin(board), name);
    assert.equal(pin(sketch), pin(board), name);
  }
});
