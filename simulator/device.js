// device.js: runs PocketOS, compiled to WebAssembly, on the emulated board of board.cpp.
// Works in a browser and in Node.
//
//   const device = await Device.create(await WebAssembly.compile(bytes), world);
//   device.run(500);            lets half a second pass
//   device.press('select');     presses and releases a button
//
// `world` is what surrounds the board. Everything in it is optional.
//   networks  [{ name, password, signal }]      Wi-Fi in range
//   files     { '/PocketOS/photos/sun.jpg': Uint8Array or text }
//   card      false when no SD card is inserted
//   answer    url => ({ status, body })         the internet; null means that nobody answers
//   latency   milliseconds until an answer arrives
//   time      what a time server says at the start, in milliseconds since 1970
//   flash     the stored settings of an earlier run, from device.flash()
//   seed      makes games repeatable
//   onFrame   called when the picture or the backlight has changed
//   onLog     called with every line for the serial monitor

export const SCREEN = 128;
export const PINS = { up: 1, select: 2, down: 3 };

const encoder = new TextEncoder(), decoder = new TextDecoder();

export class Device {
  #board;
  #world;

  static async create(module, world = {}) {
    const device = new Device();
    await device.#connect(module, world);
    return device;
  }

  async #connect(module, world) {
    this.#world = world;
    const host = {
      frame: () => world.onFrame?.(this),
      log: (at, size) => world.onLog?.(this.#text(at, size)),
      get: (at, size) => this.#get(this.#text(at, size)),
    };
    const system = {
      clock_time_get: (id, precision, at) => { this.#view().setBigUint64(at, this.#board.board_clock(), true); return 0; },
      proc_exit: code => { throw new Error(`The firmware stopped with code ${code}`); },
    };
    const instance = await WebAssembly.instantiate(module, {
      host,
      // The C library asks for files and the like at the start. 8 means: there is no such file.
      wasi_snapshot_preview1: new Proxy(system, { get: (known, name) => known[name] ?? (() => 8) }),
    });
    const board = this.#board = instance.exports;
    board._initialize();

    board.board_real_time(world.time ?? Date.now());
    board.board_seed(world.seed ?? 1 + Math.floor(Math.random() * 1e9));
    board.board_latency(world.latency ?? 450);
    board.board_card(world.card ?? true);
    for (const network of world.networks ?? []) this.addNetwork(network);
    for (const [path, data] of Object.entries(world.files ?? {})) this.writeFile(path, data);
    if (world.flash) this.#give([world.flash], at => board.board_flash_write(at, world.flash.length));
    board.board_start();
  }

  // ---- Time and buttons

  get now() { return this.#board.board_now(); }                     // milliseconds since the start
  run(ms) { this.#board.board_run(this.now + ms); }
  runUntil(ms) { this.#board.board_run(ms); }

  down(button) { this.#board.board_button(PINS[button], true); }
  up(button) { this.#board.board_button(PINS[button], false); }
  press(button, ms = 70) {
    this.down(button);
    this.run(ms);
    this.up(button);
    this.run(70);
  }

  // ---- What there is to see

  // The picture as red, green, blue and alpha bytes, as an eye in front of the display sees it.
  screen() {
    const at = this.#board.board_screen();
    return new Uint8ClampedArray(this.#board.memory.buffer.slice(at, at + SCREEN * SCREEN * 4));
  }
  get backlight() { return this.#board.board_backlight() / 255; }

  // ---- The world around it

  setCard(there) { this.#board.board_card(there); }
  writeFile(path, data) {
    const bytes = typeof data === 'string' ? encoder.encode(data) : data;
    this.#give([path, bytes], (name, at) => this.#board.board_file_write(name, at, bytes.length));
  }
  readFile(path) { return this.#give([path], name => this.#board.board_file_read(name)) ? this.#result() : null; }

  addNetwork({ name, password = '', signal = -60 }) {
    this.#give([name, password], (a, b) => this.#board.board_network(a, b, signal));
  }
  clearNetworks() { this.#board.board_networks_clear(); }

  // The settings in flash. Give them to the next Device to restart the board.
  flash() { this.#board.board_flash_read(); return this.#result(); }

  // ---- A phone that sets the board up

  get hotspot() { return this.#board.board_hotspot() !== 0; }
  get hotspotPassword() { return this.hotspot ? decoder.decode(this.#result()) : null; }    // what the code on the screen says
  joinHotspot(password) { return this.#give([password], at => this.#board.board_phone_join(at)) !== 0; }

  // Sends a request and lets time pass until the answer is there. Returns null when the board cannot be reached.
  request(method, path, body = '') {
    const sent = this.#give([path, body], (a, b) => this.#board.board_request(method === 'POST', a, b));
    if (!sent) return null;
    for (let tries = 0; tries < 50 && !this.#board.board_answer(); tries++) this.run(5);
    const status = this.#board.board_answer();
    if (!status) return null;
    const answer = decoder.decode(this.#result()), split = answer.indexOf('\n\n');
    const headers = Object.fromEntries(answer.slice(0, split).split('\n').map(line => line.split(/: (.*)/s).slice(0, 2)));
    return { status, headers, body: answer.slice(split + 2) };
  }

  // ---- For tests: a text drawn with the fonts of the firmware

  drawText(text, font = 1) {
    this.#give([text], at => this.#board.board_text(at, font));
    const [width, height, ...dots] = this.#result();
    return { width, height, dots };
  }

  // ---- Memory of the board

  #view() { return new DataView(this.#board.memory.buffer); }
  #text(at, size) { return decoder.decode(new Uint8Array(this.#board.memory.buffer, at, size)); }
  #result() {
    const at = this.#board.board_result(), size = this.#board.board_result_size();
    return new Uint8Array(this.#board.memory.buffer.slice(at, at + size));
  }

  // Copies texts and bytes into the board's memory, calls `use` with their addresses and tidies up.
  #give(items, use) {
    const addresses = items.map(item => {
      const bytes = typeof item === 'string' ? encoder.encode(item + '\0') : item;
      const at = this.#board.board_alloc(bytes.length || 1);
      new Uint8Array(this.#board.memory.buffer, at, bytes.length).set(bytes);
      return at;
    });
    const answer = use(...addresses);
    addresses.forEach(at => this.#board.board_free(at));
    return answer;
  }

  #get(url) {
    const answer = this.#world.answer?.(url);
    if (!answer) return -1;
    const bytes = encoder.encode(answer.body ?? '');
    this.#give([bytes], at => this.#board.board_result_write(at, bytes.length));
    return answer.status;
  }
}
