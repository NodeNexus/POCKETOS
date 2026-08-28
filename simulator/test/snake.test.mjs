import assert from 'node:assert/strict';
import { test } from 'node:test';
import { SCREEN } from '../device.js';
import { back, expectText, find, open, shows, start } from './helpers.mjs';
import { CYAN, GREEN, RED, look, panel, play } from './players.mjs';

const COLUMNS = 21, ROWS = 19;

function board(device) {
  const picture = look(device), cells = [];
  let head = null, apple = null;
  for (let y = 0; y < ROWS; y++) for (let x = 0; x < COLUMNS; x++) {
    const color = picture[(13 + y * 6 + 2) * SCREEN + 1 + x * 6 + 2];
    cells.push(color === CYAN || color === GREEN);
    if (color === CYAN) head = { x, y };
    if (color === RED) apple = { x, y };
  }
  return { cells, head, apple };
}

// The first step of the shortest way from the head to the apple, or any free step.
function plan({ cells, head, apple }, heading) {
  const free = (x, y) => x >= 0 && y >= 0 && x < COLUMNS && y < ROWS && !cells[y * COLUMNS + x];
  const steps = [[1, 0], [-1, 0], [0, 1], [0, -1]].filter(([x, y]) => x !== -heading[0] || y !== -heading[1]);
  const seen = new Set([head.y * COLUMNS + head.x]), queue = steps.filter(([x, y]) => free(head.x + x, head.y + y)).map(step => ({ x: head.x + step[0], y: head.y + step[1], first: step }));
  const fallback = queue[0]?.first ?? heading;
  for (const at of queue) {
    if (at.x === apple?.x && at.y === apple?.y) return at.first;
    for (const [x, y] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
      const next = (at.y + y) * COLUMNS + at.x + x;
      if (!free(at.x + x, at.y + y) || seen.has(next)) continue;
      seen.add(next);
      queue.push({ x: at.x + x, y: at.y + y, first: at.first });
    }
  }
  return fallback;
}

test('Snake: a careful player eats 25 apples, then a wall ends the game', async () => {
  const device = await play('Snake', { seed: 5 });
  let heading = [1, 0], last = board(device).head, eaten = 0, turnsLeft = 0;
  const limit = device.now + 400000;
  while (eaten < 25 && device.now < limit) {
    const state = board(device);
    assert.ok(state.head, `died with ${eaten} apples`);
    if (state.head.x !== last.x || state.head.y !== last.y) {
      heading = [state.head.x - last.x, state.head.y - last.y];
      assert.equal(Math.abs(heading[0]) + Math.abs(heading[1]), 1, 'the head moves one cell at a time');
      last = state.head;
      const [x, y] = plan(state, heading);
      if (x !== heading[0] || y !== heading[1]) {
        if (x === -1 && heading[1]) turnsLeft++;
        device.press(heading[0] ? (y > 0 ? 'down' : 'up') : (x > 0 ? 'down' : 'up'), 40);
      }
      eaten = state.cells.filter(Boolean).length - 3;
    }
    device.run(5);
  }
  assert.ok(eaten >= 25, `${eaten} apples`);
  assert.ok(turnsLeft > 0, 'the snake also turned left');

  while (!panel(device, 'Game over')) device.run(100);
  expectText(device, 'New best!');
  const score = Number([...Array(60).keys()].reverse().find(n => shows(device, `Score ${n}`)));
  assert.ok(score >= 25);
  back(device);
  assert.ok(find(device, String(score)), 'the list shows the best score');

  const again = await start({ flash: device.flash() });
  open(again, 'Games');
  assert.ok(find(again, String(score)), 'also after a restart');
});

test('Snake: two quick presses make a U-turn', async () => {
  const device = await play('Snake', { seed: 3 });
  const before = board(device).head;
  device.press('down', 35);
  device.press('down', 35);                                 // down, then right again
  device.run(700);
  const after = board(device).head;
  assert.ok(after.y > before.y && after.x > before.x, `${JSON.stringify(before)} to ${JSON.stringify(after)}`);
});
