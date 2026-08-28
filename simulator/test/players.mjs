// players.mjs: what the game tests share.

import { SCREEN } from '../device.js';
import { choose, expectText, find, open, start } from './helpers.mjs';

// The colours of the dark theme as they come out of the display.
const five = v => v >> 3 << 3 | v >> 5, six = v => v >> 2 << 2 | v >> 6;
const rgb  = (r, g, b) => (0xFF000000 | five(b) << 16 | six(g) << 8 | five(r)) >>> 0;
export const CYAN = rgb(0, 180, 216), GREEN = rgb(60, 200, 100), RED = rgb(240, 70, 80), WHITE = rgb(220, 224, 232);

export async function play(name, world = {}) {
  const device = await start(world);
  open(device, 'Games');
  choose(device, name);
  expectText(device, 'SELECT: play');
  device.press('select');
  return device;
}

export const look = device => new Uint32Array(device.screen().buffer);

// Is the panel open that says "Game over", "You win!" or "Pause"? Looks at one place only, which is quick.
export function panel(device, title) {
  const { width } = device.drawText(title, 2);
  return find(device, title, 2, { left: Math.trunc((SCREEN - width) / 2), top: 39 }) !== null;
}

// The middle of all dots of a colour inside a part of the screen, or null.
export function center(picture, color, left, top, right, bottom) {
  let count = 0, sumX = 0, sumY = 0;
  for (let y = top; y < bottom; y++) for (let x = left; x < right; x++) if (picture[y * SCREEN + x] === color) { count++; sumX += x; sumY += y; }
  return count ? { x: sumX / count, y: sumY / count } : null;
}

// Keeps the wanted button down and lets go of the other one.
export function hold(device, wanted) {
  for (const name of ['up', 'down']) device[name === wanted ? 'down' : 'up'](name);
}
