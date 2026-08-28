// build.mjs: compiles the firmware for the simulator, as simulator/pocketos.wasm.
//
//   pip install ziglang==0.17.1        the C++ compiler, or put `zig` on the PATH
//   node simulator/build.mjs
//
// The libraries come from the folder of the Arduino IDE. Set ARDUINO_LIBRARIES if yours is elsewhere.

import { spawnSync } from 'node:child_process';
import { existsSync, readdirSync } from 'node:fs';
import { homedir } from 'node:os';
import { dirname, join, relative } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url)), root = dirname(here);

const libraries = [
  process.env.ARDUINO_LIBRARIES,
  join(homedir(), 'Documents', 'Arduino', 'libraries'),
  join(homedir(), 'Arduino', 'libraries'),
].find(folder => folder && existsSync(join(folder, 'TFT_eSPI')));
if (!libraries) throw new Error('TFT_eSPI, TJpg_Decoder and ArduinoJson were not found. Install them with the Library Manager, or set ARDUINO_LIBRARIES.');

const compilers = process.env.ZIG ? [[process.env.ZIG]] : [['zig'], ['python', '-m', 'ziglang'], ['python3', '-m', 'ziglang']];
const compiler = compilers.find(([program, ...rest]) => spawnSync(program, [...rest, 'version']).status === 0);
if (!compiler) throw new Error('No Zig compiler. Install it with: pip install ziglang==0.17.1');

const sources = readdirSync(join(root, 'src'), { recursive: true }).filter(name => name.endsWith('.cpp')).map(name => join(root, 'src', name));
const [program, ...first] = compiler;
const built = spawnSync(program, [
  ...first, 'c++', '-target', 'wasm32-wasi', '-mexec-model=reactor', '-Os', '-s', '-fno-exceptions', '-fno-rtti',
  '-Wall', '-DARDUINOJSON_ENABLE_ARDUINO_STRING=1',
  '-I', join(here, 'shims'), '-I', root,
  // Warnings in the libraries are not ours to fix, so they count as system headers.
  ...['TFT_eSPI', 'TJpg_Decoder/src', 'ArduinoJson/src'].flatMap(folder => ['-isystem', join(libraries, folder)]),
  join(here, 'sketch.cpp'), join(here, 'board.cpp'), join(here, 'libraries.cpp'), join(libraries, 'TJpg_Decoder/src/tjpgd.c'), ...sources,
  '-o', join(here, 'pocketos.wasm'),
], { stdio: 'inherit' });
if (built.status) process.exit(built.status);
console.log(`Built ${relative(process.cwd(), join(here, 'pocketos.wasm'))}`);
