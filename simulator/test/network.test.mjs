import assert from 'node:assert/strict';
import { test } from 'node:test';
import { HOME, NOON, back, choose, down, expectText, find, home, open, readPassword, select, shows, start, up, waitFor } from './helpers.mjs';

const NAGPUR   = { results: [{ name: 'Nagpur', latitude: 21.14631, longitude: 79.08491 }] };
const FORECAST = {
  utc_offset_seconds: 19800,
  current: { temperature_2m: 24.6, relative_humidity_2m: 48, weather_code: 2, wind_speed_10m: 9.4, is_day: 1 },
  daily: { time: ['2026-12-26', '2026-12-27', '2026-12-28'], weather_code: [2, 61, 95], temperature_2m_max: [28.4, 26.4, 23.7], temperature_2m_min: [13.2, 15.8, -0.4] },
};
const json   = value => ({ status: 200, body: JSON.stringify(value) });
const online = url => url.includes('geocoding-api') ? json(NAGPUR) : url.includes('//api.open-meteo.com') ? json(FORECAST) : null;

const form = fields => new URLSearchParams(fields).toString();
const FIELDS = { ssid: 'Home', password: 'correct horse', place: 'Nagpur', monitor: '' };

// Opens the setup screen, reads the password from it like a person and joins with a phone.
function joinWithPhone(device) {
  down(device);                                             // text instead of the code
  expectText(device, 'PocketOS-Setup', '192.168.4.1');
  const password = readPassword(device);
  assert.ok(device.joinHotspot(password));
  device.run(300);
  return password;
}

async function connected(world = {}) {
  const device = await start({ networks: [HOME], answer: online, ...world });
  open(device, 'Weather');
  select(device);
  joinWithPhone(device);
  assert.equal(device.request('POST', '/api/save', form(FIELDS)).status, 200);
  waitFor(device, '24', 12);
  return device;
}

test('a phone sets up Wi-Fi, weather and clock', async () => {
  const asked = [];
  const device = await start({
    networks: [{ name: 'Cafe', signal: -71 }, HOME, { name: 'Zoë\'s "net"', password: '12345678', signal: -80 }],
    answer: url => { asked.push(url); return online(url); },
  });
  open(device, 'Weather');
  expectText(device, 'No city yet.');
  select(device);
  assert.ok(device.hotspot);
  assert.equal(device.request('GET', '/'), null, 'nobody gets in without the password');
  assert.ok(!device.joinHotspot('00000000'));
  joinWithPhone(device);

  const page = device.request('GET', '/');
  assert.equal(page.status, 200);
  assert.match(page.headers['Content-Type'], /text\/html/);
  assert.match(page.body, /<title>[^<]*PocketOS/);

  let state = JSON.parse(device.request('GET', '/api/state').body);
  assert.equal(state.scanning, true);
  device.run(2500);
  state = JSON.parse(device.request('GET', '/api/state').body);
  assert.deepEqual(state, {
    ssid: '', place: '', monitor: '', scanning: false,
    networks: [{ name: 'Home', signal: -52, open: false }, { name: 'Cafe', signal: -71, open: true }, { name: 'Zoë\'s "net"', signal: -80, open: false }],
  });

  const answer = device.request('POST', '/api/save', form({ ...FIELDS, monitor: ' http://192.168.1.50:5000/ ' }));
  assert.deepEqual([answer.status, answer.body], [200, 'Saved.']);
  device.run(2000);
  assert.ok(!device.hotspot, 'the setup closes by itself');
  waitFor(device, 'Wi-Fi connected');
  waitFor(device, 'Some clouds');
  device.run(2000);                                         // until the message is gone
  expectText(device, 'Nagpur', '25', '9 km/h 48%', 'Today', 'Sun', 'Mon', '28/13', '26/16', '24/0');
  assert.equal(asked.length, 2);
  assert.match(asked[0], /name=Nagpur$/);
  assert.match(asked[1], /latitude=21\.1463&longitude=79\.0849/);

  // The clock follows the city: noon in London is half past five in Nagpur.
  expectText(device, '17:30');
  home(device);
  open(device, 'Tools');
  choose(device, 'Clock');
  expectText(device, '17:30', 'Sat 26 Dec');

  // After a restart it connects by itself.
  const again = await start({ networks: [HOME], answer: online, flash: device.flash(), time: NOON + 3600000 });
  waitFor(again, '18:30', 6);
  again.run(2000);
  open(again, 'Weather');
  waitFor(again, 'Some clouds');
});

test('the setup page refuses what cannot work and says why', async () => {
  const device = await start({ networks: [HOME] });
  open(device, 'Network');
  choose(device, 'Set up by phone');
  joinWithPhone(device);
  for (const [change, reason] of [
    [{ ssid: '' }, 'Choose a network.'],
    [{ ssid: 'x'.repeat(33) }, 'Choose a network.'],
    [{ password: 'short' }, 'A Wi-Fi password has at least 8 characters.'],
    [{ password: 'x'.repeat(64) }, 'That password is too long.'],
    [{ place: 'x'.repeat(61) }, 'That entry is too long.'],
  ]) {
    const answer = device.request('POST', '/api/save', form({ ...FIELDS, ...change }));
    assert.deepEqual([answer.status, answer.body], [400, reason]);
  }
  assert.ok(device.hotspot);

  // Phones ask for an address of their maker to see if there is internet. That leads to the page.
  const elsewhere = device.request('GET', '/generate_204');
  assert.deepEqual([elsewhere.status, elsewhere.headers.Location], [302, 'http://192.168.4.1/']);
});

test('the password of the hotspot is new each time', async () => {
  const device = await start({ networks: [HOME] });
  open(device, 'Network');
  const seen = new Set();
  for (let i = 0; i < 4; i++) {
    choose(device, 'Set up by phone');
    seen.add(joinWithPhone(device));
    back(device);
    assert.ok(!device.hotspot);
  }
  assert.equal(seen.size, 4);
});

test('a wrong Wi-Fi password is reported once and tried again quietly', async () => {
  const device = await start({ networks: [HOME] });
  open(device, 'Network');
  choose(device, 'Set up by phone');
  joinWithPhone(device);
  device.request('POST', '/api/save', form({ ...FIELDS, password: 'wrong password' }));
  waitFor(device, 'No Wi-Fi connection', 25);
  device.run(5000);
  let again = false;
  for (let i = 0; i < 600; i++) { device.run(100); again ||= shows(device, 'No Wi-Fi connection'); }
  assert.ok(!again);
  assert.equal(device.log.filter(line => line.includes('Connecting to Home')).length, 2);

  // Saving the right one works at once, and the old page shows what was typed before.
  if (device.backlight === 0) device.press('down');
  home(device);
  open(device, 'Network');
  choose(device, 'Set up by phone');
  joinWithPhone(device);
  assert.equal(JSON.parse(device.request('GET', '/api/state').body).ssid, 'Home');
  device.request('POST', '/api/save', form(FIELDS));
  waitFor(device, 'Wi-Fi connected', 6);
});

test('changing only the city keeps the Wi-Fi password', async () => {
  const device = await connected();
  home(device);
  open(device, 'Network');
  choose(device, 'Set up by phone');
  joinWithPhone(device);
  assert.equal(device.request('POST', '/api/save', form({ ...FIELDS, password: '', place: 'Pune' })).status, 200);
  waitFor(device, 'Wi-Fi connected', 6);
});

test('a lost connection comes back by itself', async () => {
  const device = await connected();
  home(device);
  open(device, 'Network');
  expectText(device, '192.168.1.73', 'dBm');
  device.clearNetworks();
  device.run(3000);
  expectText(device, 'connecting');
  device.run(20000);
  device.addNetwork(HOME);
  device.run(40000);
  if (device.backlight === 0) device.press('down');
  expectText(device, '192.168.1.73');
  choose(device, 'Signal');
  expectText(device, 'excellent', 'last minute');
});

test('"Look around" lists the networks, strongest first', async () => {
  const device = await start({ networks: [{ name: 'Far', signal: -88 }, { name: 'Near', signal: -40 }, { name: '', signal: -60 }] });
  open(device, 'Network');
  choose(device, 'Look around');
  expectText(device, 'Wi-Fi is off.');
  home(device);
  open(device, 'Setup');
  choose(device, 'Wi-Fi');
  choose(device, 'Wi-Fi');
  expectText(device, 'on');
  home(device);
  open(device, 'Network');
  choose(device, 'Look around');
  expectText(device, 'Looking around...');
  waitFor(device, 'Near');
  const tops = ['Near', '(hidden)', 'Far'].map(name => find(device, name).top);
  assert.deepEqual(tops, [...tops].sort((a, b) => a - b));
});

test('weather: every failure is explained and "again" works', async () => {
  let reply = () => json({ generationtime_ms: 1 });
  const device = await connected({ answer: online });
  assert.ok(device);

  const other = await start({ networks: [HOME], answer: url => reply(url) });
  open(other, 'Weather');
  select(other);
  joinWithPhone(other);
  other.request('POST', '/api/save', form(FIELDS));
  waitFor(other, 'Place not found.', 10);
  reply = () => null;
  select(other);
  waitFor(other, 'No answer.');
  reply = () => ({ status: 503, body: '' });
  select(other);
  waitFor(other, 'Service error.');
  reply = () => ({ status: 200, body: '<html>Please log in</html>' });
  select(other);
  waitFor(other, 'Unclear answer.');
  reply = online;
  select(other);
  waitFor(other, 'Some clouds');
});

test('every kind of weather has a name that fits and a picture', async () => {
  let code = 0;
  const device = await connected({ answer: url => url.includes('//api.open-meteo.com') ? json({ ...FORECAST, current: { ...FORECAST.current, weather_code: code } }) : online(url) });
  const names = new Set();
  for (code of [0, 1, 2, 3, 45, 48, 51, 53, 55, 56, 57, 61, 63, 65, 66, 67, 71, 73, 75, 77, 80, 81, 82, 85, 86, 95, 96, 99]) {
    select(device);
    device.run(600);
    assert.ok(!shows(device, '..'), `code ${code} has a name that is too long`);
    assert.ok(!shows(device, 'Unknown'), `code ${code} has no name`);
    names.add(Buffer.from(device.screen().slice(0, 128 * 80 * 4)).toString('latin1'));
  }
  assert.ok(names.size >= 20);
});

test('the weather is asked for every quarter of an hour, not more', async () => {
  let asked = 0;
  const device = await connected({ answer: url => { asked++; return online(url); } });
  const before = asked;
  device.run(14 * 60000);
  assert.equal(asked, before);
  device.run(2 * 60000);
  assert.equal(asked, before + 1);
});

test('Monitor shows a Raspberry Pi and says when it does not answer', async () => {
  let pi = json({ name: 'raspberrypi', cpu: 31.4, ram: 2048, ram_total: 8192, temp: 48.5 });
  const device = await start({ networks: [HOME], answer: url => url === 'http://192.168.1.50:5000/status' ? pi : online(url) });
  open(device, 'Monitor');
  expectText(device, 'No Raspberry Pi yet.');
  home(device);
  open(device, 'Network');
  choose(device, 'Set up by phone');
  joinWithPhone(device);
  device.request('POST', '/api/save', form({ ...FIELDS, monitor: '192.168.1.50:5000' }));
  device.run(5000);
  home(device);
  open(device, 'Monitor');
  waitFor(device, 'raspberrypi');
  expectText(device, 'Processor', '31 %', '2.0/8.0 GB', '48.5 C');
  pi = null;
  waitFor(device, 'No answer from', 8);
  expectText(device, '192.168.1.50:5000');
  pi = { status: 200, body: 'hello' };
  select(device);
  waitFor(device, 'Unclear answer from');
  pi = json({ cpu: 95, temp: 82 });                         // an older service without all values
  select(device);
  waitFor(device, 'Raspberry Pi');
  expectText(device, '95 %', '82.0 C');
  pi = json({ name: 'nas', cpu: 4, ram: 900, ram_total: 2048, temp: null });      // no sensor
  select(device);
  waitFor(device, 'nas');
  expectText(device, 'unknown');
});

test('"Forget network" removes the password from the board', async () => {
  const device = await connected();
  home(device);
  open(device, 'Setup');
  choose(device, 'Wi-Fi');
  expectText(device, 'Home', 'connected');
  choose(device, 'Forget network');
  expectText(device, 'Forget it?');
  up(device);
  select(device);
  expectText(device, 'Network forgotten', 'No network yet');
  back(device);
  assert.ok(!Buffer.from(device.flash()).includes('correct horse'));
});

test('the pet gets hungry while you are away', async () => {
  const SAVE = '/PocketOS/saves/pet.json', read = device => new TextDecoder().decode(device.readFile(SAVE));
  const before = await connected();
  home(before);
  open(before, 'Pet');
  home(before);
  const { hunger, seen } = JSON.parse(read(before));
  assert.ok(Math.abs(seen - before.now / 1000 - NOON / 1000) < 5, 'saved with the time');

  // One point every ten minutes, but never more than 50, so that a holiday does not empty all three bars.
  for (const [hours, lost] of [[3, 18], [24 * 14, 50]]) {
    const after = await start({ networks: [HOME], answer: online, files: { [SAVE]: read(before) }, flash: before.flash(), time: NOON + (hours * 60 + 2) * 60000 });
    after.run(6000);
    open(after, 'Pet');
    if (lost === 50) expectText(after, 'I am hungry');
    home(after);
    assert.equal(JSON.parse(read(after)).hunger, hunger - lost, `after ${hours} hours`);
  }
});
