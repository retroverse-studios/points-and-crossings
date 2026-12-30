// Takes the pictures of the screen for the posters, the box and the web page,
// from the running cartridge. Needs `make` first.
//   node tools/shots.mjs            all of them, in site/img
import fs from 'node:fs';
import { createRequire } from 'node:module';
import { start, readSymbols } from '../tests/console.mjs';

const root = decodeURI(new URL('..', import.meta.url).pathname), out = root + 'site/img/';
readSymbols(root + 'build/points.sym');
const COIN = 1, LOW = 2, FAST = 3, STILL = 4, RAMP = 5, AIR = 6, BOLT = 7;
const c = await start(root + 'build/points.bin', 12);
const go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) c.frame(); };
const all = (name, v) => v.forEach((x, i) => c.poke(name, x, i));

// Sets a scene in the middle of a run and takes the picture four frames later.
function scene(file, { place = 0, night = 0, lane = 1, bend = 10, things = [], jump = 0, fly = 0, coins = 0x12, dist = 0x0134, stars = 1, bolt = 0, plain = 0 }) {
  const look = place * 2 + night;
  c.poke('options', plain ? 0x88 : 8); c.poke('state', 1); c.poke('wait', 0); c.poke('again', 0);
  for (const n of ['look', 'lookOld', 'chosen']) c.poke(n, look);
  c.poke('place', place); c.poke('night', night); c.poke('nightAt', 0); c.poke('townNew', 1);
  c.poke('kind', 0, 0); c.poke('kind', 0, 1); c.poke('kind', 0, 2); c.poke('kind', 0, 3); c.poke('gap', 250); c.poke('runLeft', 0); c.poke('pending', 0);
  c.poke('jump', 0); c.poke('fly', 0); c.poke('bolt', 0); c.poke('turned', 0); go(4);
  c.poke('lane', lane); c.poke('runX', [41, 76, 111][lane]); c.poke('speed', 1); c.poke('speedLo', 0);
  c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 9);
  c.poke('coins', coins); c.poke('distHi', dist >> 8); c.poke('distLo', dist & 255); c.poke('stars', stars); c.poke('level', 1);
  all('kind', [0, 1, 2, 3].map((i) => things[i]?.[0] ?? 0)); all('where', [0, 1, 2, 3].map((i) => things[i]?.[1] ?? 0)); all('far', [0, 1, 2, 3].map((i) => (things[i]?.[2] ?? 0) + 4));
  c.poke('gap', 250); c.poke('jump', jump ? jump + 4 : 0); c.poke('fly', fly ? fly + 4 : 0); c.poke('bolt', bolt); c.poke('frame', 8); go(4);     // when a train's rail is red
  c.save(out + file + '.png');
}

go(100); go(3, 'right'); go(100);
c.poke('lane', 0); all('kind', [COIN, COIN, STILL, 0]); all('where', [0, 0, 2, 0]); all('far', [44, 68, 100, 0]); c.poke('gap', 250); c.poke('runLeft', 0); c.poke('pending', 0); c.poke('bendNow', 10); c.poke('bendTo', 10); c.poke('bendTime', 9); c.poke('jump', 0); c.poke('fly', 0);
go(14); c.save(out + 'title.png');
// HOW TO PLAY, and the code behind it.
go(3, 'up'); go(3); if (c.peek('wait') !== 5) { go(3, 'up'); go(3); } go(3, 'fire'); go(6); c.save(out + 'how.png'); go(3, 'down'); go(6); c.save(out + 'code.png'); go(3, 'fire'); go(3); go(3, 'fire'); go(3);
go(3, 'fire'); go(3);

scene('city', { place: 0, bend: 13, lane: 1, things: [[FAST, 0, 40], [STILL, 2, 78], [COIN, 1, 116]] });
scene('city-night', { place: 0, night: 1, bend: 6, lane: 2, jump: 13, things: [[LOW, 2, 22], [COIN, 1, 52], [COIN, 0, 88]] });
scene('safari', { place: 1, bend: 10, lane: 0, fly: 70, things: [[AIR, 0, 26], [FAST, 2, 56], [AIR, 0, 110]] });
scene('safari-night', { place: 1, night: 1, bend: 14, lane: 1, things: [[LOW, 1, 40], [STILL, 0, 66], [COIN, 2, 104]] });
scene('water', { place: 2, bend: 7, lane: 2, things: [[FAST, 1, 42], [LOW, 0, 80], [COIN, 2, 116]] });
scene('water-night', { place: 2, night: 1, bend: 12, lane: 0, jump: 13, things: [[LOW, 0, 22], [STILL, 1, 50], [COIN, 2, 88]] });
scene('space', { place: 4, bend: 10, lane: 1, things: [[FAST, 0, 42], [STILL, 2, 78], [COIN, 1, 116]] });
scene('mountain', { place: 3, bend: 13, lane: 1, things: [[FAST, 0, 40], [STILL, 2, 78], [COIN, 1, 116]] });
scene('mountain-night', { place: 3, night: 1, bend: 6, lane: 2, things: [[STILL, 1, 40], [LOW, 0, 78], [COIN, 2, 110]] });
scene('space-night', { place: 4, night: 1, bend: 5, lane: 2, things: [[BOLT, 1, 42], [LOW, 1, 80], [COIN, 2, 118]] });
scene('bolt', { place: 1, lane: 2, bend: 10, things: [[BOLT, 0, 42], [LOW, 0, 80]] });
scene('double', { place: 0, lane: 1, bolt: 145, bend: 12, coins: 0x38, things: [[COIN, 1, 36], [COIN, 1, 70], [COIN, 1, 106]] });
scene('ramp-air', { place: 0, lane: 1, bend: 10, things: [[RAMP, 1, 34], [AIR, 1, 70], [AIR, 1, 106]] });
scene('ramp-track', { place: 0, lane: 1, bend: 10, things: [[RAMP, 1, 34], [COIN, 1, 70], [COIN, 1, 106]] });
scene('zigzag', { place: 4, lane: 0, bend: 10, things: [[COIN, 0, 32], [COIN, 1, 60], [COIN, 0, 94], [COIN, 1, 130]] });
scene('contrast', { place: 2, lane: 2, bend: 10, plain: 1, things: [[LOW, 1, 40], [STILL, 0, 66], [COIN, 2, 104]] });
c.poke('frame', 0); scene('warning', { place: 0, lane: 1, bend: 10, things: [] });
c.poke('pending', 1); c.poke('runLane', 1); c.poke('gap', 250); for (let i = 0; i < 20 && c.peek('warn') !== 0x42; i++) go(1); go(1); c.save(out + 'warning.png');
c.poke('pending', 0); c.poke('state', 2); c.poke('wait', 0); c.poke('stars', 0); c.poke('level', 5); c.poke('frame', 0x80); go(3); c.save(out + 'over.png');
// The report of a run, and its code.
[21, 28, 17, 9, 0, 0, 0, 0, 0, 0, 0x75, 0x31, 0x01, 3, 4, 2, 0x23, 0x24, 1, 0x33, 1, 0x16, 3, 0x24, 3, 0x27].forEach((x, i) => c.poke(0xf066, x, i));
c.poke('distHi', 3); c.poke('distLo', 0x78); c.poke('place', 3); c.poke('chosen', 0); go(3, 'down'); go(3); c.poke('frame', 0x80); go(3); c.save(out + 'report.png'); go(3, 'down'); go(12); c.save(out + 'report-code.png');

// The colours, for the programs that draw the posters.
const require = createRequire(import.meta.url);
const P = require('6502.ts/lib/machine/stella/tia/palette').NTSC;
const hex = Array.from({ length: 128 }, (_, i) => { const v = P[i]; return '#' + [v & 255, (v >> 8) & 255, (v >> 16) & 255].map((x) => x.toString(16).padStart(2, '0')).join(''); });
fs.writeFileSync(root + 'tools/palette.json', JSON.stringify(hex));
console.log(hex[0x0e >> 1], hex[0x1e >> 1], hex[0x44 >> 1]);
