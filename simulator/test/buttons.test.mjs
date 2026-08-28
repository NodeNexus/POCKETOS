import assert from 'node:assert/strict';
import { test } from 'node:test';
import { back, choose, chosenApp, down, expectText, home, open, select, shows, start } from './helpers.mjs';

test('a press of a few milliseconds is only a bounce', async () => {
  const device = await start();
  for (let i = 0; i < 10; i++) { device.down('down'); device.run(8); device.up('down'); device.run(8); }
  device.run(100);
  assert.equal(chosenApp(device), 'Games');
});

test('holding DOWN goes on through a list', async () => {
  const device = await start();
  device.down('down');
  device.run(800 + 150 * 3 + 100);
  device.up('down');
  device.run(200);
  assert.notEqual(chosenApp(device), 'Weather');
  assert.notEqual(chosenApp(device), 'Games');
});

test('holding SELECT goes one step back, holding it longer goes home', async () => {
  const device = await start();
  open(device, 'Setup');
  choose(device, 'Screen');
  expectText(device, 'Brightness');
  back(device);
  expectText(device, 'Colours', 'About');                   // still in Setup
  back(device);
  assert.equal(chosenApp(device), 'Setup');                 // now at home, on the same app

  select(device);
  choose(device, 'Screen');
  home(device);
  assert.equal(chosenApp(device), 'Setup');
});

test('the light dims after 20 s and goes off after a minute', async () => {
  const device = await start();
  const bright = device.backlight;
  device.run(15000);
  assert.equal(device.backlight, bright);
  device.run(7000);
  assert.ok(device.backlight > 0 && device.backlight < bright / 2);
  device.run(35000);
  assert.ok(device.backlight > 0);
  device.run(8000);
  assert.equal(device.backlight, 0);

  device.press('down');                                     // this press only wakes it up
  assert.equal(device.backlight, bright);
  assert.equal(chosenApp(device), 'Games');
  device.press('down');
  assert.equal(chosenApp(device), 'Weather');
});

test('a press while the light is dimmed counts', async () => {
  const device = await start();
  device.run(25000);
  down(device);
  assert.equal(chosenApp(device), 'Weather');
});

test('a held button does not wake and act at the same time', async () => {
  const device = await start();
  open(device, 'Tools');
  device.run(65000);
  assert.equal(device.backlight, 0);
  back(device);
  assert.ok(device.backlight > 0);
  assert.ok(shows(device, 'Stopwatch'), 'still in Tools');
});

test('"never" keeps the screen on', async () => {
  const device = await start();
  open(device, 'Setup');
  choose(device, 'Screen');
  for (let i = 0; i < 2; i++) choose(device, 'Screen off');
  expectText(device, 'never');
  home(device);
  const bright = device.backlight;
  device.run(100000);
  assert.equal(device.backlight, bright);
});
