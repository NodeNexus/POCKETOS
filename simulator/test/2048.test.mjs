// The same moves on a second board that follows the published rules.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import { SCREEN } from '../device.js';
import { expectText, shows } from './helpers.mjs';
import { look, panel, play } from './players.mjs';

function tiles(device) {
  const values = [];
  for (let y = 0; y < 4; y++) for (let x = 0; x < 4; x++) {
    let value = 0;
    for (let v = 2; v <= 2048; v *= 2) {
      const at = find2048(device, v, x, y);
      if (at) value = v;
    }
    values.push(value);
  }
  return values;
}
function find2048(device, value, x, y) {
  const font = value > 999 ? 1 : 2, { width, height, dots } = device.drawText(String(value), font), picture = look(device);
  const left = 9 + x * 28 + Math.trunc((26 - width) / 2) + 1, top = 15 + y * 28 + (font === 1 ? 9 : 5);
  const color = picture[(top + Math.floor(dots.indexOf(1) / width)) * SCREEN + left + dots.indexOf(1) % width];
  return dots.every((dot, i) => (picture[(top + Math.floor(i / width)) * SCREEN + left + i % width] === color) === Boolean(dot));
}

function pushed(values, dx, dy) {
  const out = [...values];
  let gained = 0;
  for (let line = 0; line < 4; line++) {
    const places = [0, 1, 2, 3].map(i => { const along = dx + dy > 0 ? 3 - i : i; return dx ? line * 4 + along : along * 4 + line; });
    const row = places.map(i => values[i]).filter(Boolean), merged = [];
    while (row.length) {
      const first = row.shift();
      if (row[0] === first) { row.shift(); merged.push(first * 2); gained += first * 2; } else merged.push(first);
    }
    places.forEach((place, i) => { out[place] = merged[i] ?? 0; });
  }
  return { out, gained };
}

test('2048 follows the rules for a whole game', async () => {
  const device = await play('2048', { seed: 9 });
  device.run(100);
  let values = tiles(device), score = 0, sideways = false, moves = 0;
  assert.equal(values.filter(Boolean).length, 2);

  for (; moves < 400 && !panel(device, 'Game over'); moves++) {
    // Prefers down and left, like most people.
    const options = [[0, 1], [-1, 0], [1, 0], [0, -1]].map(([x, y]) => ({ x, y, ...pushed(values, x, y) }));
    const move = options.find(({ out }) => out.some((value, i) => value !== values[i]));
    assert.ok(move, 'the game should have ended');
    if (Boolean(move.x) !== sideways) { device.press('select', 40); sideways = !sideways; }
    device.press(move.x + move.y > 0 ? 'down' : 'up', 40);
    device.run(40);
    const now = panel(device, 'Game over') ? null : tiles(device);
    score += move.gained;
    if (!now) break;
    const changed = now.map((value, i) => [value, move.out[i]]).filter(([a, b]) => a !== b);
    assert.equal(changed.length, 1, `move ${moves}: exactly one new tile`);
    assert.ok(changed[0][1] === 0 && [2, 4].includes(changed[0][0]));
    assert.ok(shows(device, String(score)), `move ${moves}: the score is ${score}`);
    values = now;
  }
  assert.ok(panel(device, 'Game over'), `ended after ${moves} moves`);
  expectText(device, `Score ${score}`);
});
