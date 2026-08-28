// helpers.mjs: what the tests share. They use the buttons and read the screen, like a person does.

import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { Device, SCREEN } from '../device.js';

const wasm = await WebAssembly.compile(await readFile(new URL('../pocketos.wasm', import.meta.url)));

export const NOON  = Date.UTC(2026, 11, 26, 12, 0);         // a Saturday
export const HOME  = { name: 'Home', password: 'correct horse', signal: -52 };
export const APPS  = ['Games', 'Weather', 'Tools', 'Files', 'Network', 'Photos', 'Pet', 'Monitor', 'Setup'];

export async function start(world = {}) {
  const log = [], frames = [];
  const device = await Device.create(wasm, {
    seed: 1, time: NOON, onLog: line => log.push(line),
    onFrame: d => { if (world.film) frames.push({ at: d.now, backlight: d.backlight, screen: d.screen() }); },
    ...world,
  });
  device.log = log;
  device.frames = frames;
  device.run(400);
  return device;
}

// Where a text stands on the screen, or null. Its dots must all have one colour, and nothing around
// them may have that colour. `place` {left, top} looks at one place only.
export function find(device, text, font = 1, place = null) {
  const { width, height, dots } = device.drawText(text, font);
  const picture = new Uint32Array(device.screen().buffer);
  const ink = [], paper = [];
  dots.forEach((dot, i) => (dot ? ink : paper).push(Math.floor(i / width) * SCREEN + i % width));
  for (let top = place?.top ?? 0; top <= (place?.top ?? SCREEN - height); top++) {
    for (let left = place?.left ?? 0; left <= (place?.left ?? SCREEN - width + 1); left++) {
      const from = top * SCREEN + left, color = picture[from + ink[0]];
      if (ink.every(at => picture[from + at] === color) && !paper.some(at => picture[from + at] === color)) return { left, top, width, height, color };
    }
  }
  return null;
}

export const shows = (device, text, font = 1) => find(device, text, font) !== null;

export function expectText(device, ...texts) {
  for (const text of texts) {
    const found = [1, 2, 4, 6].some(font => shows(device, text, font));
    assert.ok(found, `"${text}" should be on the screen`);
  }
}

// The password on the screen that helps a phone to join.
export function readPassword(device) {
  const top = find(device, '2. Password').top + 9;
  let password = '';
  for (let digit = 1; digit <= 8; digit++) {
    const next = [...'0123456789'].find(d => find(device, password + d, 2, { left: 4, top }));
    assert.ok(next, `digit ${digit} of the password should be readable`);
    password += next;
  }
  return password;
}

// Lets time pass until the text appears.
export function waitFor(device, text, seconds = 5) {
  const until = device.now + seconds * 1000;
  while (device.now < until) {
    if ([1, 2, 4].some(font => shows(device, text, font))) return;
    device.run(50);
  }
  assert.fail(`"${text}" did not appear within ${seconds} s`);
}

export const pixel = (device, x, y) => new Uint32Array(device.screen().buffer)[y * SCREEN + x];

// ---- Moving around

export const down   = (device, times = 1) => { for (let i = 0; i < times; i++) device.press('down'); };
export const up     = (device, times = 1) => { for (let i = 0; i < times; i++) device.press('up'); };
export const select = device => { device.press('select'); device.run(300); };
export const back   = device => { device.press('select', 900); device.run(300); };
export const home   = device => { device.press('select', 2100); device.run(300); };

// The name of the chosen app has another colour than the eight others.
export function chosenApp(device) {
  const colors = APPS.map(name => find(device, name)?.color);
  assert.ok(colors.every(Boolean), 'all names of the home screen should be readable');
  return APPS.find((name, i) => colors.filter(color => color === colors[i]).length === 1);
}

export function open(device, name) {
  for (let i = 0; i < APPS.length && chosenApp(device) !== name; i++) down(device);
  assert.equal(chosenApp(device), name);
  select(device);
}

// In a list the chosen row is filled. Its first two columns stay empty in every row.
export const isChosen = (device, at) => pixel(device, 7, at.top + 3) !== pixel(device, 0, at.top + 3);

export function choose(device, label) {
  for (let i = 0; i < 40; i++) {
    const at = find(device, label);
    if (at && isChosen(device, at)) return select(device);
    down(device);
  }
  assert.fail(`There is no row "${label}"`);
}
