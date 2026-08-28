import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { test } from 'node:test';
import { SCREEN } from '../device.js';
import { back, choose, chosenApp, down, expectText, find, home, isChosen, open, pixel, select, shows, start, up, waitFor } from './helpers.mjs';

const photo = async name => new Uint8Array(await readFile(new URL(`../card/${name}`, import.meta.url)));
const FOLDER = '/PocketOS/photos/';

test('Files goes down into folders and back up again', async () => {
  const device = await start({ files: { '/zebra.txt': 'z', '/Apple.txt': 'a', '/music/songs/one.txt': 'la la', '/.hidden': 'x' } });
  open(device, 'Files');
  expectText(device, 'PocketOS', 'photos', 'saves');
  back(device);
  expectText(device, 'SD card');
  assert.ok(isChosen(device, find(device, 'PocketOS')), 'the folder we came from is chosen');
  assert.ok(!shows(device, '.hidden'));
  const tops = ['music', 'PocketOS', 'Apple.txt', 'zebra.txt'].map(name => find(device, name).top);
  assert.deepEqual(tops, [...tops].sort((a, b) => a - b), 'folders first, then by name');

  choose(device, 'music');
  choose(device, 'songs');
  choose(device, 'one.txt');
  expectText(device, 'la la', '1/1');
  back(device);
  expectText(device, 'songs');
  back(device);
  back(device);
  expectText(device, 'SD card');
  back(device);
  assert.equal(chosenApp(device), 'Files');
});

test('a text file is wrapped at spaces and shown page by page', async () => {
  const text = 'The quick brown fox jumps over the lazy dog.\r\n\r\nAbcdefghijklmnopqrstuvwxyzABCDEFGHIJ\n\tCafé Zürich – “naïve” Łódź…\n'
             + Array.from({ length: 30 }, (_, i) => `Line ${i + 1}`).join('\n');
  const device = await start({ files: { '/PocketOS/long name of a text file.txt': text } });
  open(device, 'Files');
  choose(device, 'long name ..');
  expectText(device, 'The quick brown fox', 'jumps over the lazy', 'dog.', 'Abcdefghijklmnopqrst', 'uvwxyzABCDEFGHIJ', 'Cafe Zurich -', '"naive" Lodz...', '1/4');
  down(device, 3);
  expectText(device, 'Line 30', '4/4');
  down(device);
  expectText(device, '4/4');
  up(device, 5);
  expectText(device, '1/4', 'The quick brown fox');
});

test('letters with accents become their plain letter', async () => {
  // Letters that cannot be taken apart into a plain letter and an accent.
  const special = { Æ: 'A', Ð: 'D', '×': 'x', Ø: 'O', Þ: 'T', ß: 's', æ: 'a', ð: 'd', '÷': '/', ø: 'o', þ: 't', Đ: 'D', đ: 'd', Ħ: 'H', ħ: 'h', ı: 'i', Ĳ: 'J', ĳ: 'j',
                    ĸ: 'k', Ŀ: 'L', ŀ: 'l', Ł: 'L', ł: 'l', ŉ: 'n', Ŋ: 'N', ŋ: 'n', Œ: 'O', œ: 'o', Ŧ: 'T', ŧ: 't', ſ: 's' };
  const letters = Array.from({ length: 0x180 - 0xC0 }, (_, i) => String.fromCodePoint(0xC0 + i));
  const rows = Array.from({ length: 12 }, (_, i) => letters.slice(i * 16, i * 16 + 16));
  const device = await start({ files: { '/PocketOS/letters.txt': rows.map(row => row.join('')).join('\n') } });
  open(device, 'Files');
  choose(device, 'letters.txt');
  rows.forEach((row, i) => {
    if (i === 10) down(device);
    expectText(device, row.map(letter => special[letter] ?? letter.normalize('NFD')[0]).join(''));
  });
});

test('files that are not text or empty do no harm', async () => {
  const device = await start({ files: { '/PocketOS/data.bin': new Uint8Array(4000), '/PocketOS/empty.txt': '', '/PocketOS/broken.jpg': 'no photo' } });
  open(device, 'Files');
  choose(device, 'data.bin');
  waitFor(device, 'Not a text file');
  choose(device, 'broken.jpg');
  waitFor(device, 'Cannot read photo', 8);
  choose(device, 'empty.txt');
  expectText(device, '1/1');
});

test('a folder with many files says that some are missing', async () => {
  const files = Object.fromEntries(Array.from({ length: 40 }, (_, i) => [`/many/file ${String(i).padStart(2, '0')}.txt`, 'x']));
  const device = await start({ files });
  open(device, 'Files');
  back(device);
  choose(device, 'many');
  up(device);
  expectText(device, 'Only 32 are shown');
});

test('a photo has the right colours and fits the screen', async () => {
  const device = await start({ files: { [FOLDER + 'colours.jpg']: await photo('../test/colours.jpg'), [FOLDER + 'tall.jpg']: await photo('../test/tall.jpg') } });
  open(device, 'Photos');
  choose(device, 'colours.jpg');
  // 320 x 240 pixels with a red, a green, a blue and a yellow quarter become 128 x 96.
  near(device, 30, 40, [255, 0, 0]);
  near(device, 98, 40, [0, 255, 0]);
  near(device, 30, 90, [0, 0, 255]);
  near(device, 98, 90, [255, 255, 0]);
  near(device, 64, 8, [0, 0, 0]);
  near(device, 64, 120, [0, 0, 0]);
  near(device, 1, 18, [255, 0, 0]);
  near(device, 126, 109, [255, 255, 0]);

  down(device);                                             // 200 x 1000 pixels, orange
  device.run(300);
  near(device, 64, 2, [255, 128, 0]);
  near(device, 64, 125, [255, 128, 0]);
  near(device, 48, 64, [0, 0, 0]);
  near(device, 80, 64, [0, 0, 0]);
});

function near(device, x, y, [r, g, b]) {
  const color = pixel(device, x, y), found = [color & 255, color >> 8 & 255, color >> 16 & 255];
  assert.ok(found.every((value, i) => Math.abs(value - [r, g, b][i]) < 24), `at ${x}, ${y}: ${found}, expected ${[r, g, b]}`);
}

test('Photos opens the chosen photo, also when other files are in between', async () => {
  const device = await start({ files: {
    [FOLDER + 'a notes.txt']: 'x', [FOLDER + 'b.jpg']: await photo('../test/colours.jpg'), [FOLDER + 'c.pdf']: 'x', [FOLDER + 'D.JPEG']: await photo('../test/tall.jpg'),
  } });
  open(device, 'Photos');
  assert.ok(!shows(device, 'a notes.txt') && !shows(device, 'c.pdf'));
  choose(device, 'D.JPEG');
  near(device, 64, 64, [255, 128, 0]);
  back(device);
  expectText(device, 'Photos', 'b.jpg');
  choose(device, 'b.jpg');
  near(device, 30, 40, [255, 0, 0]);
  home(device);
  assert.equal(chosenApp(device), 'Photos');
});

test('the slideshow goes on every four seconds until it is stopped', async () => {
  const device = await start({ files: { [FOLDER + '1.jpg']: await photo('../test/colours.jpg'), [FOLDER + '2.jpg']: await photo('../test/tall.jpg') } });
  open(device, 'Photos');
  choose(device, '1.jpg');
  select(device);
  expectText(device, 'Slideshow');
  device.run(1500);
  near(device, 30, 40, [255, 0, 0]);
  near(device, 98, 90, [255, 255, 0]);                      // nothing is left of the message
  device.run(2800);
  near(device, 64, 64, [255, 128, 0]);
  device.run(4300);
  near(device, 30, 40, [255, 0, 0]);
  device.run(90000);
  assert.ok(device.backlight > 0.5, 'the screen stays on meanwhile');
  select(device);
  device.run(2000);
  const now = new Uint32Array(device.screen().buffer);
  device.run(9000);
  assert.deepEqual(new Uint32Array(device.screen().buffer), now);
});

test('a photo that cannot be shown says so', async () => {
  const device = await start({ files: { [FOLDER + 'progressive.jpg']: await photo('../test/progressive.jpg'), [FOLDER + 'half.jpg']: (await photo('../test/colours.jpg')).slice(0, 300) } });
  open(device, 'Photos');
  choose(device, 'progressive.jpg');
  expectText(device, 'This photo cannot');
  back(device);
  choose(device, 'half.jpg');
  expectText(device, 'This photo cannot');
});
