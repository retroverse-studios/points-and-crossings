// The numbers in the guide, measured on the cartridge. Needs `make` first.
//   node tools/measure.mjs times          warnings, jumps and how long a place lasts
//   node tools/measure.mjs things 1       what comes along in nearly a lap and a half; the number rolls the dice
import { start, readSymbols } from '../tests/console.mjs';

const root = decodeURI(new URL('..', import.meta.url).pathname);
readSymbols(root + 'build/points.sym');
const [what = 'times', dice = '0'] = process.argv.slice(2);
const LANE = [41, 76, 111], NAME = ['', 'coin', 'low', 'fast', 'still', 'ramp', 'air', 'bolt'];
async function begun() {
  const c = await start(root + 'build/points.bin', 12);
  c.go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) c.frame(); };
  c.go(20 + 13 * Number(dice)); c.go(3, 'fire'); c.go(3);
  c.go(1); return c;
}
const s = (frames) => (frames / 60).toFixed(2) + ' s';
const clear = (c) => { for (let i = 0; i < 4; i++) c.poke('kind', 0, i); c.poke('gap', 250); c.poke('runLeft', 0); c.poke('pending', 0); };
const on = (c, lane) => { c.poke('lane', lane); c.poke('runX', LANE[lane]); };

if (what === 'times') {
  const c = await begun();
  const SPEEDS = [['start of the first place', 1.25], ['end of the first place', 2.02], ['end of the second', 2.34], ['end of the third', 2.65], ['end of the fourth', 2.96], ['full speed', 3], ['full speed, with the bolt', 3.5]];
  for (const [name, v] of SPEEDS) {
    const set = () => { c.poke('speed', Math.floor(v)); c.poke('speedLo', Math.round((v % 1) * 256)); c.poke('bolt', 0); c.poke('distLo', 0x10); c.poke('nightAt', 0); };
    // From the first flash of the rail, and from the first sight of it, until it is where it can hit
    clear(c); c.poke('state', 1); c.poke('jump', 0); on(c, 0); c.poke('runLane', 2); c.poke('pending', 1); c.poke('gap', 90);
    let red = 0, seen = 0;
    for (let i = 0; i < 900; i++) {
      set(); if (!c.peek('pending')) c.poke('gap', 250); c.go(1); red++;
      if (c.peek('kind') === 3) { seen++; if (c.peek('far') <= 16) break; }
    }
    // Which moments to press for a jump over something low, counted back from when it is at your feet
    const good = [];
    let feet = 0;
    for (let wait = 0; wait < 80; wait++) {
      clear(c); c.poke('state', 1); c.poke('wait', 0); c.poke('jump', 0); c.poke('stars', 0); on(c, 1); c.go(2);
      c.poke('kind', 2, 0); c.poke('where', 1, 0); c.poke('far', 90, 0);
      let hit = false, at = 0;
      for (let i = 0; i < 100; i++) { set(); c.go(1, ...(i === wait ? ['fire'] : [])); if (c.peek('state') !== 1) { hit = true; break; } if (!at && c.peek('far') <= 16) at = i; if (c.peek('kind') === 0) break; }
      if (!hit) { good.push(wait); feet = at; }
    }
    console.log(`${name} (${v}): red to here ${s(red)}, seen to here ${s(seen)}; jump from ${s(feet - good[0])} to ${s(feet - good.at(-1))} before, ${good.length} frames`);
  }
}

if (what === 'things') {
  const c = await begun(), n = {}, lanes = [0, 0, 0], levels = [];
  let last = -1, frames = 0, before = [0, 0, 0, 0], worth = 0;
  const add = (k) => (n[k] = (n[k] ?? 0) + 1);
  // Runs on the track where nothing is, so that it neither crashes nor picks anything up.
  while (c.peek('level') < 7 && frames < 40000) {
    const first = c.peek('kind') ? c.peek('where') : 0, second = c.peek('kind', 1) ? c.peek('where', 1) : first;
    on(c, [0, 1, 2].find((l) => l !== first && l !== second));
    c.go(1); frames++;
    if (c.peek('state') !== 1) { console.log('crashed'); break; }
    const top = Math.max(...[0, 1, 2, 3].map((i) => (c.peek('kind', i) ? c.peek('far', i) : 0)));
    const i = [3, 2, 1, 0].find((j) => c.peek('kind', j));
    if (i !== undefined && c.peek('far', i) === top && top > last + 1 && top > 100) { add(NAME[c.peek('kind', i)]); lanes[c.peek('where', i)]++; }
    last = i === undefined ? -1 : top;
    if (c.peek('level') !== levels.length) levels.push(frames);
  }
  console.log(JSON.stringify({ n, lanes, places: levels.map((f, i) => ((f - (levels[i - 1] ?? 0)) / 60).toFixed(1)) }));
}
