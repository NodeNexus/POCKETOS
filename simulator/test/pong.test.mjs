// The player keeps the bat at the ball.

import assert from 'node:assert/strict';
import { test } from 'node:test';
import { CYAN, WHITE, center, hold, look, panel, play } from './players.mjs';

test('Pong: five points win', async () => {
  const device = await play('Pong', { seed: 2 });
  const limit = device.now + 600000;
  while (device.now < limit && !panel(device, 'You win!') && !panel(device, 'Game over')) {
    const picture = look(device), ball = center(picture, WHITE, 0, 14, 128, 128), bat = center(picture, CYAN, 0, 12, 12, 128);
    hold(device, !ball || !bat ? null : ball.y > bat.y + 4 ? 'down' : ball.y < bat.y - 4 ? 'up' : null);
    device.run(30);
  }
  assert.ok(panel(device, 'You win!'), 'a player who always follows the ball wins');
});
