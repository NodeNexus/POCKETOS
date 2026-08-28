import assert from 'node:assert/strict';
import { test } from 'node:test';
import { back, choose, down, expectText, find, home, open, pixel, select, shows, start, up, waitFor } from './helpers.mjs';

test('without internet the clock says where the time comes from', async () => {
  const device = await start();
  open(device, 'Tools');
  choose(device, 'Clock');
  expectText(device, 'The time comes from');
  assert.ok(shows(device, '--:--'));
});

test('the stopwatch starts, stops, goes on and goes back to zero', async () => {
  const device = await start();
  open(device, 'Tools');
  choose(device, 'Stopwatch');
  expectText(device, '00:00.0', 'SELECT: start');
  const began = device.now;
  device.press('select');
  device.run(12200);
  const took = (device.now - began) / 1000;
  device.press('select');
  const shown = [0, .1, .2].map(more => `00:${(took + more).toFixed(1)}`).find(text => shows(device, text, 4));
  assert.ok(shown, `about ${took} s`);
  device.run(3000);
  expectText(device, shown);

  const again = device.now;
  device.press('select');
  home(device);                                             // it goes on while other apps are open
  device.run(5000);
  open(device, 'Tools');
  choose(device, 'Stopwatch');
  const seconds = Math.floor(Number(shown.slice(3)) + (device.now - again) / 1000);
  assert.ok([seconds - 1, seconds].some(s => [...'0123456789'].some(digit => shows(device, `00:${s}.${digit}`, 4))), `about ${seconds} s`);
  device.press('select');
  down(device);
  expectText(device, '00:00.0');
});

test('the timer rings, also with the screen off and another app open', async () => {
  const device = await start();
  open(device, 'Tools');
  choose(device, 'Timer');
  expectText(device, '05:00');
  down(device, 3);
  expectText(device, '02:00');
  up(device);
  down(device);
  select(device);
  device.run(30000);
  expectText(device, 'SELECT: pause');
  select(device);
  const paused = ['01:28', '01:29', '01:30'].find(text => shows(device, text, 6));
  assert.ok(paused);
  device.run(20000);
  expectText(device, paused, 'SELECT: go on');
  select(device);
  home(device);
  device.run(70000);
  assert.equal(device.backlight, 0);
  waitFor(device, 'Time is up!', 25);
  assert.ok(device.backlight > 0.5);
});

test('the timer stays between 1 and 99 minutes', async () => {
  const device = await start();
  open(device, 'Tools');
  choose(device, 'Timer');
  down(device, 8);
  expectText(device, '01:00');
  device.down('up');
  device.run(800 + 150 * 110);
  device.up('up');
  device.run(200);
  expectText(device, '99:00');
});

const KEYS = ['C<%/', '789*', '456-', '123+', '0.n='];

// Presses keys by walking over the grid: UP is the next row, DOWN the next column.
function calculator(device) {
  let row = 1, column = 0;
  return keys => {
    for (const key of keys) {
      const to = KEYS.findIndex(line => line.includes(key)), at = KEYS[to].indexOf(key);
      for (; row !== to; row = (row + 1) % 5) up(device);
      for (; column !== at; column = (column + 1) % 4) down(device);
      device.press('select');
    }
    device.run(60);
  };
}
const result = (device, text) => {
  const at = find(device, text, 4) ?? find(device, text, 2);
  return at && at.top < 40 && at.left + at.width === 122;
};

test('the calculator', async () => {
  const device = await start();
  open(device, 'Tools');
  choose(device, 'Calculator');
  const type = calculator(device);
  for (const [keys, expected] of [
    ['12+30=', '42'], ['C2+3*4=', '20'], ['C10-4-3=', '3'], ['C.1+.2=', '0.3'], ['C1/3*3=', '1'], ['C2/3=', '0.666666667'],
    ['C200+10%=', '220'], ['C50%', '0.5'], ['C5n*3=', '-15'], ['C7/0=', 'Error'], ['C129<<', '1'], ['C1..5=', '1.5'],
    ['C999999999*999999999=', 'Error'], ['C123456789*10=', '1.235e+09'], ['C8=+2=', '10'], ['C5+-3=', '2'], ['C007', '7'], ['C1234567890', '123456789'],
  ]) {
    type(keys);
    assert.ok(result(device, expected), `${keys} should give ${expected}`);
  }
});

test('the pet is fed and remembers it', async () => {
  const files = {}, first = await start({ files });
  open(first, 'Pet');
  expectText(first, 'Food', 'Fun', 'Rest', 'Feed');
  select(first);
  first.run(2500);
  assert.equal(JSON.parse(new TextDecoder().decode(first.readFile('/PocketOS/saves/pet.json'))).hunger, 80);
  first.run(200000);                                        // it gets hungry while you only watch
  first.press('down');
  home(first);

  // Without a card the state is kept in the flash memory.
  const second = await start({ card: false });
  second.run(4000);                                         // the message about the card covers the names
  open(second, 'Pet');
  down(second, 2);
  select(second);
  second.run(2500);
  home(second);
  const third = await start({ card: false, flash: second.flash() });
  third.run(4000);
  open(third, 'Pet');
  assert.ok(bar(third, 'Rest') > 95 && bar(third, 'Food') < 45, `rest ${bar(third, 'Rest')}, food ${bar(third, 'Food')}`);

  function bar(device, name) {
    const row = find(device, name).top + 3, empty = pixel(device, 119, find(device, 'Food').top + 3);
    let filled = 0;
    for (let x = 38; x < 120; x++) if (pixel(device, x, row) !== empty) filled++;
    return Math.round(filled / 82 * 100);
  }
});
