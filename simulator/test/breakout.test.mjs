// The player keeps the bat below the ball.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import { find } from './helpers.mjs';
import { CYAN, WHITE, center, hold, look, panel, play } from './players.mjs';

test('Breakout: the wall can be cleared and the next level begins', async () => {
  const device = await play('Breakout', { seed: 4 });
  const limit = device.now + 900000;
  const level2 = () => find(device, 'Level 2', 1, { left: 3, top: 2 }) !== null;
  let lives = 3;
  device.press('select');
  while (device.now < limit && !level2() && !panel(device, 'Game over')) {
    const picture = look(device), ball = center(picture, WHITE, 0, 14, 128, 128), bat = center(picture, CYAN, 0, 110, 128, 128);
    if (find(device, 'SELECT', 1, { left: 46, top: 84 })) { lives--; device.press('select'); }
    // Aims a little beside the middle, so that the ball does not go up and down on the same line for ever.
    const aim = ball && bat ? ball.x + 5 * Math.sin(device.now / 2100) - bat.x : 0;
    hold(device, aim > 3 ? 'down' : aim < -3 ? 'up' : null);
    device.run(20);
  }
  assert.ok(level2(), `lives left: ${lives}, after ${Math.round(device.now / 1000)} s`);
});
