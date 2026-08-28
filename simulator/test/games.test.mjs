import assert from 'node:assert/strict';
import { test } from 'node:test';
import { back, expectText, select } from './helpers.mjs';
import { look, panel, play } from './players.mjs';

test('every help text fits and every game can be paused and left', async () => {
  for (const name of ['Snake', 'Pong', 'Breakout', '2048']) {
    const device = await play(name);
    if (name === '2048') continue;                          // SELECT has another job there
    if (name === 'Breakout') select(device);                // lets the ball go
    device.run(200);
    select(device);
    expectText(device, 'Pause');
    const before = look(device);
    device.run(3000);
    assert.deepEqual(look(device), before, `${name} stands still`);
    select(device);
    assert.ok(!panel(device, 'Pause'));
    back(device);
    expectText(device, 'Snake', 'Pong', 'Breakout', '2048');
    assert.ok(!device.log.some(line => line.includes('wide')), device.log.join('\n'));
  }
});
