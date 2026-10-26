// page.js: the simulator in a browser. device.js runs the firmware; this file draws the device and
// plays the world around it: the SD card, a Wi-Fi network, the weather service, a Raspberry Pi and a phone.

import { Device, SCREEN } from './device.js';

const $ = id => document.getElementById(id);
const NETWORK = { name: 'Home', password: 'pocket123', signal: -54 };
const SAMPLES = ['sunset.jpg', 'boat.jpg', 'city.jpg'];
const TEXTS = {
  '/PocketOS/Welcome.txt': 'Welcome to PocketOS!\n\nThis file is on the SD card. Long lines wrap at a space, and UP and DOWN turn the pages.\n\nThe three photos in this folder open in Photos and here in Files.\n\nHold SELECT to go back.\n',
  '/Lists/Shopping.txt': 'Milk\nBread\nTomatoes\nCoffee\nLime soda\n',
  '/Lists/Ideas.txt': 'A box for the board\nA smaller battery\nMore games\n',
};

// ---- The world

const tidy = text => text.trim().replace(/(^|[\s-])\p{L}/gu, letter => letter.toUpperCase());

function answer(address) {
  const url = new URL(address), json = value => ({ status: 200, body: JSON.stringify(value) });
  if (url.hostname === 'geocoding-api.open-meteo.com') {
    return json({ results: [{ name: tidy(url.searchParams.get('name')), latitude: 21.1463, longitude: 79.0849 }] });
  }
  if (url.hostname === 'api.open-meteo.com') {
    const code = +$('weather').value, degrees = +$('temperature').value, day = 86400000, hour = new Date().getHours();
    const dates = [0, 1, 2].map(i => new Date(Date.now() - new Date().getTimezoneOffset() * 60000 + i * day).toISOString().slice(0, 10));
    return json({
      utc_offset_seconds: -new Date().getTimezoneOffset() * 60,      // every city has the time of this computer
      current: { temperature_2m: degrees, relative_humidity_2m: [45, 48, 45, 63, 73, 95].includes(code) ? 82 : 48, weather_code: code, wind_speed_10m: code === 95 ? 38 : 9, is_day: hour > 6 && hour < 19 ? 1 : 0 },
      daily: { time: dates, weather_code: [code, 2, 0], temperature_2m_max: [degrees + 2, degrees + 1, degrees + 3], temperature_2m_min: [degrees - 7, degrees - 6, degrees - 6] },
    });
  }
  if (url.pathname === '/status') {
    const cpu = Math.max(0, Math.min(100, +$('load').value + 6 * Math.sin(performance.now() / 2600)));
    return json({ name: 'raspberrypi', cpu, ram: 1700 + 22 * cpu, ram_total: 7820, temp: 41 + cpu / 3 });
  }
  return null;
}

// ---- The device

const wasm = await WebAssembly.compile(await (await fetch('pocketos.wasm')).arrayBuffer());
const files = { ...TEXTS };
for (const name of SAMPLES) files[`/PocketOS/photos/${name}`] = new Uint8Array(await (await fetch(`card/${name}`)).arrayBuffer());

const canvas = $('screen').getContext('2d');
let device, frames, began, log;
let joined = null, stays = 0;      // the phone: the Wi-Fi password it used, and until when its page stays

async function start(flash) {
  frames = [];
  log = [];
  // The start takes two seconds on the board and a few milliseconds here. The pictures wait in line
  // until their moment comes.
  device = await Device.create(wasm, {
    files, flash, answer, card: $('card').checked, networks: $('wifi').checked ? [NETWORK] : [],
    onFrame: board => frames.push({ at: board.now, picture: board.screen(), light: board.backlight }),
    onLog: line => { log.push(line); if (log.length > 200) log.shift(); $('log').textContent = log.join('\n'); $('log').scrollTop = 1e6; },
  });
  began = performance.now();
}

function draw({ picture, light }) {
  // A backlight at half power still looks bright to the eye.
  const strength = light ? .25 + .75 * Math.sqrt(light) : 0;
  for (let i = 0; i < picture.length; i++) if (i % 4 < 3) picture[i] *= strength;
  canvas.putImageData(new ImageData(picture, SCREEN, SCREEN), 0, 0);
}

function tick() {
  requestAnimationFrame(tick);
  if (!device) return;
  let time = performance.now() - began;
  if (time - device.now > 250) { began += time - device.now - 50; time = device.now + 50; }    // the page was asleep
  if (time > device.now) device.runUntil(time);
  let next;
  while (frames.length && frames[0].at <= time) next = frames.shift();
  if (next) draw(next);
  showPhone();
}

await start();
tick();

// ---- Buttons

const buttons = Object.fromEntries([...document.querySelectorAll('[data-button]')].map(node => [node.dataset.button, node]));
const press = (name, isDown) => { device[isDown ? 'down' : 'up'](name); buttons[name].classList.toggle('pressed', isDown); };

for (const [name, node] of Object.entries(buttons)) {
  node.addEventListener('pointerdown', event => { node.setPointerCapture(event.pointerId); press(name, true); });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture', 'blur']) node.addEventListener(type, () => press(name, false));
  node.addEventListener('contextmenu', event => event.preventDefault());
}

const KEYS = { ArrowUp: 'up', ArrowDown: 'down', Enter: 'select', ' ': 'select' };
function key(event, isDown) {
  const focused = event.target.dataset?.button, usesKeys = event.target.closest?.('input, select, summary, label, button:not([data-button])');
  const name = focused && (event.key === 'Enter' || event.key === ' ') ? focused : KEYS[event.key];
  if (!name || usesKeys) return;
  event.preventDefault();
  if (!event.repeat) press(name, isDown);
}
addEventListener('keydown', event => key(event, true));
addEventListener('keyup', event => key(event, false));

// ---- Controls

const say = text => { $('message').textContent = text; };

$('card').onchange = () => {
  device.setCard($('card').checked);
  say($('card').checked ? 'The card is in. Setup > Storage finds it.' : 'The card is out. PocketOS notices after a restart.');
};
$('wifi').onchange = () => { $('wifi').checked ? device.addNetwork(NETWORK) : device.clearNetworks(); };
$('weather').onchange = $('temperature').onchange = () => say('SELECT in the Weather app asks for the new weather.');
for (const [id, unit] of [['temperature', '°C'], ['load', '%']]) {
  const show = () => { $(`${id}-text`).textContent = `${$(id).value.replace('-', '−')} ${unit}`; };
  $(id).addEventListener('input', show);
  show();
}
$('restart').onclick = async () => { say(''); await start(device.flash()); };

$('file').onchange = async () => {
  const [file] = $('file').files;
  if (!file) return;
  const isPhoto = /\.jpe?g$/i.test(file.name), path = `/PocketOS/${isPhoto ? 'photos/' : ''}${file.name}`;
  $('file').value = '';
  if (file.size > 12e6) return say('That file is too big for this page.');
  files[path] = new Uint8Array(await file.arrayBuffer());
  device.writeFile(path, files[path]);
  say(`${file.name} is on the card now. It never leaves your browser. Open ${isPhoto ? 'Photos' : 'Files'} to see it.`);
};

// ---- The phone: shows the setup page that the firmware serves. Its requests come back here.

const BRIDGE = `<script>
window.fetch = (path, options = {}) => new Promise((done, fail) => {
  const id = Math.random();
  addEventListener('message', function got({ data }) {
    if (data.id !== id) return;
    removeEventListener('message', got);
    data.answer ? done(new Response(data.answer.body, { status: data.answer.status })) : fail(new TypeError('No answer'));
  });
  parent.postMessage({ id, path, method: options.method || 'GET', body: String(options.body || '') }, '*');
});
</` + 'script>';

function showPhone() {
  const now = performance.now(), password = device.hotspotPassword;
  if (password && password === joined) stays = now + 2500;         // time to read "Saved."
  const outdated = joined && password && password !== joined;      // a new Wi-Fi: the phone has to join again
  const open = !outdated && (password !== null || now < stays);
  if (open !== $('phone').hidden) return;
  $('phone').hidden = !open;
  $('phone-page').hidden = true;
  $('phone-page').srcdoc = '';
  $('scan').hidden = false;
  $('phone-text').textContent = 'PocketOS has opened its own Wi-Fi. A real phone scans the code on the screen.';
  joined = null;
  if (open && matchMedia('(max-width: 860px)').matches) $('phone').scrollIntoView({ behavior: 'smooth', block: 'nearest' });
}

$('scan').onclick = () => {
  const password = device.hotspotPassword;
  const page = password && device.joinHotspot(password) && device.request('GET', '/');
  if (!page) return;
  joined = password;
  $('phone-text').textContent = `This page comes from the firmware. The pretend network is called ${NETWORK.name}, its password is ${NETWORK.password}.`;
  $('scan').hidden = true;
  $('phone-page').hidden = false;
  $('phone-page').srcdoc = page.body.replace('<head>', `<head>${BRIDGE}`);
};

addEventListener('message', ({ source, data }) => {
  if (source !== $('phone-page').contentWindow || !data?.path) return;
  source.postMessage({ id: data.id, answer: joined ? device.request(data.method, data.path, data.body) : null }, '*');
});
