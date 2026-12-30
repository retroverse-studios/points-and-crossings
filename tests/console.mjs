// An Atari 2600 without a window, for the tests. The emulator is 6502.ts,
// by Christian Speckner.
import { createRequire } from 'node:module';
import { deflateSync } from 'node:zlib';
import fs from 'node:fs';

const require = createRequire(import.meta.url);
const get = (p) => { const m = require('6502.ts/lib/machine/stella/' + p); return m.default ?? m; };
const Board = get('Board'), Config = get('Config'), Factory = get('cartridge/CartridgeFactory');

export const symbols = new Map();
export function readSymbols(file) {
  for (const line of fs.readFileSync(file, 'utf8').split('\n')) {
    const m = /^(\S+)\s+([0-9a-fA-F]{4})\b/.exec(line);
    if (m) symbols.set(m[1], parseInt(m[2], 16));
  }
}

export async function start(romFile, step = 228) {
  const cart = await new Factory().createCartridge(fs.readFileSync(romFile));
  const board = new Board(Config.create({ tvMode: 0 }), cart);
  const video = board.getVideoOutput(), bus = board.getBus();
  const width = video.getWidth(), height = video.getHeight();
  const c = { width, height, frames: 0, pixels: null, clock: 0, lines: 0, writes: null, sound: {} };
  let vsync = 0;
  video.setSurfaceFactory(() => {
    const px = new Uint32Array(width * height);
    const s = { getWidth: () => width, getHeight: () => height, getBuffer: () => px, getByteOrder: () => 0, fill: (v) => (px.fill(v), s) };
    return s;
  });
  video.newFrame.addHandler((s) => { c.pixels = s.getBuffer().slice(); s.release?.(); });
  const write = bus.write.bind(bus);
  // A frame is counted from one vertical sync to the next.
  bus.write = (a, v) => {
    if (!(a & 0x1080)) {
      const r = a & 0x3f;
      if (r === 0) {
        if ((v & 2) && !vsync) { c.lines = Math.round((c.clock - c.syncAt) / 228); c.syncAt = c.clock; c.frames++; }
        vsync = v & 2;
      }
      if (r >= 0x15 && r <= 0x1a) c.sound[r] = v;
      if (c.writes) c.writes.push([r, v, c.clock - c.syncAt]);
    }
    return write(a, v);
  };
  // Tells when the timer is set, and when it is read.
  c.hook = (tell) => {
    const w = bus.write, r = bus.read.bind(bus);
    bus.write = (a, v) => { if ((a & 0x1fff) === 0x296) tell('set', v, c.clock); return w(a, v); };
    bus.read = (a) => { if ((a & 0x1fff) === 0x284) tell('read', 0, c.clock); return r(a); };
  };
  board.boot();
  const j = board.getJoystick0();
  const b = { left: j.getLeft(), right: j.getRight(), up: j.getUp(), down: j.getDown(), fire: j.getFire(), reset: board.getControlPanel().getResetButton(), select: board.getControlPanel().getSelectSwitch(), mono: board.getControlPanel().getColorSwitch() };
  c.syncAt = 0;
  c.press = (...names) => { for (const k in b) b[k].toggle(names.includes(k)); };
  c.frame = () => { const f = c.frames; let n = 0; while (c.frames === f) { board.tick(step); c.clock += step; if (++n > 228 * 4000 / step) throw new Error('the program stopped making frames'); } };
  const at = (n) => (typeof n === 'number' ? n : symbols.get(n) ?? (() => { throw new Error('no symbol ' + n); })());
  c.peek = (n, i = 0) => bus.peek(at(n) + i);
  c.poke = (n, v, i = 0) => write(at(n) + i, v);
  c.pc = () => board.getCpu().state.p;
  c.tick = (n) => { board.tick(n); c.clock += n; };
  c.save = (file) => savePng(file, c.pixels, width, height);
  return c;
}

const crcs = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
function chunk(type, data) {
  const body = Buffer.concat([Buffer.from(type), data]);
  let crc = 0xffffffff;
  for (const x of body) crc = crcs[(crc ^ x) & 255] ^ (crc >>> 8);
  const out = Buffer.alloc(body.length + 8);
  out.writeUInt32BE(data.length, 0); body.copy(out, 4); out.writeUInt32BE((crc ^ 0xffffffff) >>> 0, body.length + 4);
  return out;
}
export function savePng(file, px, w, h, sx = 4, sy = 2) {
  const raw = Buffer.alloc((w * sx * 3 + 1) * h * sy);
  let p = 0;
  for (let y = 0; y < h * sy; y++) {
    raw[p++] = 0;
    for (let x = 0; x < w * sx; x++) {
      const v = px[((y / sy) | 0) * w + ((x / sx) | 0)];
      raw[p++] = v & 255; raw[p++] = (v >> 8) & 255; raw[p++] = (v >> 16) & 255;
    }
  }
  const head = Buffer.alloc(13);
  head.writeUInt32BE(w * sx, 0); head.writeUInt32BE(h * sy, 4); head[8] = 8; head[9] = 2;
  fs.writeFileSync(file, Buffer.concat([Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', head), chunk('IDAT', deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
}
