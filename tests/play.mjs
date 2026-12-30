// Plays the cartridge and checks it. Run `make -j8 test` to run the parts
// side by side, or `node tests/play.mjs meet` for one of them. The long parts
// take a number, which decides how the dice fall. For `rails` it is which of
// the three ways of drawing to look at, and for `things` and
// `colours` it is the place.
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { start, readSymbols } from './console.mjs';

readSymbols('build/points.sym');
const model = JSON.parse(fs.readFileSync('build/gen/model.json', 'utf8'));
const COIN = 1, FENCE = 2, TRAIN = 3, SLOW = 4, RAMP = 5, AIRCOIN = 6, BOLT = 7;
const NAMES = { [COIN]: 'coin', [FENCE]: 'fence', [TRAIN]: 'fast', [SLOW]: 'slow', [RAMP]: 'ramp', [AIRCOIN]: 'coin', [BOLT]: 'bolt' };
let failed = 0;
const check = (name, ok, more = '') => { console.log(`${ok ? 'ok  ' : 'FAIL'} ${name}${more ? ': ' + more : ''}`); if (!ok) failed++; };
const part = process.argv[2] ?? 'meet';
let seed = 12345 + 7919 * Number(process.argv[3] ?? 0);
const FRAMES = 5000;
const random = (n) => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) % n;

// Counts the lines of each frame and tells all about the first odd one.
function watcher(c) {
  const seen = {};
  const told = new Set();
  const names = ['kind', 'where', 'far'];
  return {
    seen,
    look() {
      // Whatever is in the list has to be in order, nearest first.
      // The report borrows its memory.
      const far = c.peek('state') === 4 ? [] : [0, 1, 2, 3].filter((i) => c.peek('kind', i)).map((i) => c.peek('far', i));
      if (far[0] < 20 && far[1] < 20) seen['two at once'] = (seen['two at once'] ?? 0) + 1;
      if (far.some((f, i) => i && f <= far[i - 1])) seen['out of order'] = (seen['out of order'] ?? 0) + 1;
      seen[c.lines] = (seen[c.lines] ?? 0) + 1;
      if (c.lines === 262 || told.has(c.lines) || told.size > 3) return;
      told.add(c.lines);
      const four = (n) => [0, 1, 2, 3].map((i) => c.peek(n, i)).join();
      console.log(`    odd frame, ${c.lines} lines:`, names.map((n) => n + ' ' + four(n)).join('; '),
        ['state', 'event', 'bendNow', 'runX', 'jump', 'fly', 'place', 'speed', 'speedLo', 'night', 'nightAt', 'distHi', 'distLo', 'coins', 'turned', 'runLeft', 'pending', 'delay', 'top', 'end'].map((n) => n + ' ' + c.peek(n)).join(', '));
    },
    ok: () => Object.keys(seen).length === 1 && seen[262] > 0,
  };
}

// Puts the game in a place, by day or night.
const toPlace = (c, p, night = 0) => { const look = p * 2 + night; for (const n of ['look', 'lookOld', 'chosen']) c.poke(n, look); c.poke('place', p); c.poke('night', night); c.poke('nightAt', 0); c.poke('townNew', 1); };

async function begun() {
  const c = await start('build/points.bin', 12);
  c.go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) c.frame(); };
  // The dice are rolled on every frame, so the wait decides the game.
  c.go(20); c.go(13 * Number(process.argv[3] ?? 0)); c.go(3, 'fire'); c.go(3);
  // The first line of the track. The city's sky starts above it.
  c.trackTop = (() => { for (let y = 0; y < c.height; y++) if ((c.pixels[y * c.width + 12] & 0xffffff) !== 0) return y; })() + model.skyLines + 1;
  c.put = (...things) => {
    for (let i = 0; i < 4; i++) {
      const [k, w, f] = things[i] ?? [0, 0, 0];
      c.poke('kind', k, i); c.poke('where', w, i); c.poke('far', f, i);
    }
    c.poke('pending', 0);
    c.poke('runLeft', 0);
    c.poke('gap', 250);
  };
  return c;
}

// --- What happens when the runner meets things ---------------------------
if (part === 'meet') {
  const c = await begun();
  check('fire starts a run', c.peek('state') === 1);
  c.put([COIN, 1, 50]); c.go(50);
  check('a coin on your track is collected', c.peek('coins') === 1 && c.peek('state') === 1);
  c.put([COIN, 0, 50]); c.go(50);
  check('a coin on another track is not', c.peek('coins') === 1);
  c.put([FENCE, 2, 50]); c.go(50);
  check('a barrier on another track does no harm', c.peek('state') === 1);
  c.put([FENCE, 1, 40]); c.go(12); c.go(3, 'up'); c.go(30);
  check('a barrier can be jumped', c.peek('state') === 1);
  c.put([TRAIN, 1, 60]); c.go(5); c.go(2, 'left'); c.go(40);
  check('a train can be dodged', c.peek('state') === 1 && c.peek('lane') === 0);
  c.put([FENCE, 0, 40]); c.go(40);
  check('a barrier you run into stops you', c.peek('state') === 2);
  c.go(60); c.go(3, 'fire');
  check('fire starts again after a crash', c.peek('state') === 1 && c.peek('coins') === 0);
  c.go(3);
  c.put([TRAIN, 1, 60]); c.go(12); c.go(3, 'up'); c.go(30);
  check('a train cannot be jumped', c.peek('state') === 2);
  c.go(3, 'reset'); c.go(2);
  check('RESET starts again at once', c.peek('state') === 1);
  // Slow things, ramps, and coins in the air.
  c.put([SLOW, 1, 50]); c.go(12); c.go(3, 'up'); c.go(30);
  check('somebody on the track cannot be jumped', c.peek('state') === 2);
  const again = () => { c.go(3, 'reset'); c.go(3); };
  again(); c.put([SLOW, 0, 50]); c.go(50);
  check('but does no harm on another track', c.peek('state') === 1);
  c.put([AIRCOIN, 1, 50]); c.go(50);
  check('a coin in the air is out of reach on foot', c.peek('coins') === 0);
  for (const speed of [[1, 0x40], [3, 0]]) {
    again(); c.poke('speed', speed[0]); c.poke('speedLo', speed[1]);
    c.put([RAMP, 1, 50], [AIRCOIN, 1, 86], [AIRCOIN, 1, 122], [AIRCOIN, 1, 158]);
    let high = 0, frames = 0;
    for (let f = 0; f < 250 / (speed[0] + speed[1] / 256); f++) { c.go(1); high = Math.max(high, c.peek('height')); if (c.peek('height')) frames++; }
    check(`a ramp throws you up to all three coins at speed ${speed[0]}`, c.peek('coins') === 3 && high === 17 && c.peek('height') === 0 && c.peek('state') === 1, `${c.peek('coins')} coins, ${high} rows up, ${frames} frames in the air`);
  }
  for (const speed of [[1, 0x40], [3, 0]]) {
    const set = () => { again(); c.poke('speed', speed[0]); c.poke('speedLo', speed[1]); c.put([RAMP, 1, 60], [COIN, 1, 96], [COIN, 1, 132], [COIN, 1, 168]); };
    // Long enough for all of these to go by, and not for the game to add more.
    const pass = Math.ceil(190 / (speed[0] + speed[1] / 256));
    set(); c.go(pass);
    check(`from a ramp you fly over coins on the track at speed ${speed[0]}`, c.peek('coins') === 0 && c.peek('state') === 1, `${c.peek('coins')} coins`);
    // Jump when the ramp is close, by an amount that depends on the speed.
    set(); while (c.peek('far') > 18 + 7 * (speed[0] + speed[1] / 256)) c.go(1);
    c.go(2, 'up'); let flew = 0; for (let f = 0; f < pass; f++) { c.go(1); if (c.peek('fly')) flew++; }
    check(`jump the ramp and you get all three at speed ${speed[0]}`, c.peek('coins') === 3 && flew === 0, `${c.peek('coins')} coins`);
    set(); c.go(3, 'left'); while (c.peek('far') > 8 && c.peek('kind') === RAMP) c.go(1); c.go(3, 'right'); c.go(Math.ceil(pass * 0.8));
    check(`go round it and come back, and you get all three at speed ${speed[0]}`, c.peek('coins') === 3, `${c.peek('coins')} coins`);
  }
  again(); c.put([AIRCOIN, 1, 50]); while (c.peek('far') > 32) c.go(1); c.go(2, 'up'); c.go(40);
  check('a well-timed jump reaches a coin in the air', c.peek('coins') === 1);
  again(); c.put([RAMP, 0, 50]); c.go(50);
  check('a ramp on another track does nothing', c.peek('fly') === 0);
  for (const [kind, name] of [[TRAIN, 'train'], [SLOW, 'person']]) {
    again(); c.put([RAMP, 1, 40], [kind, 1, 110]); c.go(110);
    check(`you can fly over a ${name}`, c.peek('state') === 1 && c.peek('kind') === 0);
  }
  again(); c.put([RAMP, 1, 40]); c.go(30); c.go(2, 'left'); c.go(8);
  check('you can change track in the air', c.peek('lane') === 0 && c.peek('fly') > 0);
}

// --- The lightning bolt ------------------------------------------------------
if (part === 'bolt') {
  const c = await begun();
  const w = watcher(c);
  const again = () => { c.go(3, 'reset'); c.go(3); };
  const go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) { c.frame(); w.look(); } };
  // How far things move in 40 frames.
  const pace = () => { c.put([COIN, 0, 144]); c.poke('lane', 2); const z = c.peek('far'); go(20); return (z - c.peek('far')) / 20; };
  for (const [speed, lo] of [[1, 0x40], [3, 0]]) {
    again(); const set = () => { c.poke('speed', speed); c.poke('speedLo', lo); };
    set(); const plain = pace();
    c.poke('lane', 1); go(20); set(); c.put([BOLT, 1, 30]); go(25); set();
    const taken = c.peek('bolt') > 100, fast = pace();
    check(`the bolt makes you faster, from ${speed + lo / 256}`, taken && Math.abs(fast - Math.min(plain + 0.75, 3.5)) < 0.1, `${plain} to ${fast} a frame`);
  }
  again(); c.put([BOLT, 1, 30]); let n = 0; while (!c.peek('bolt') && n++ < 60) go(1);
  n = 0; while (c.peek('bolt') && n < 999) { if (n % 40 === 0) c.put(); go(1); n++; }
  check('it lasts five seconds', n > 290 && n < 310, `${n} frames`);
  again(); c.put([COIN, 1, 30]); go(30); const one = c.peek('coins'); c.poke('bolt', 100); c.put([COIN, 1, 30]); go(30);
  check('coins count double with it', one === 1 && c.peek('coins') === 3);
  c.poke('coins', 0x49); c.poke('bolt', 100); c.put([COIN, 1, 30]); go(30);
  check('and nothing is lost when they make a star', c.peek('stars') === 1 && c.peek('coins') === 1);
  c.poke('stars', 0); c.poke('bolt', 100); c.put([SLOW, 1, 30]); go(30);
  check('a crash ends it', c.peek('state') === 2 && c.peek('bolt') === 0);
  again(); c.put([RAMP, 1, 40], [BOLT, 1, 100]); go(90);
  check('it is out of reach from a ramp', c.peek('bolt') === 0);
  // Where the game puts it.
  let bolts = 0, mine = 0, fenced = 0, was = 0;
  again();
  for (let f = 0; f < 9000; f++) {
    c.poke('distLo', 0x10); c.poke('speed', 3); c.poke('speedLo', 0); c.poke('bolt', 0);
    if (c.peek('state') === 2) { c.poke('state', 1); c.poke('kind', 0); }
    c.press(...(f % 60 < 2 ? [['left', 'right'][random(2)]] : [])); const lane = c.peek('lane'); c.frame(); w.look();
    const last = [3, 2, 1, 0].find((i) => c.peek('kind', i)) ?? 0, now = c.peek('kind', last) === BOLT;
    if (now && !was) { bolts++; if (c.peek('where', last) === lane) mine++; }
    if (was && !now && c.peek('kind', last) === FENCE) fenced++;
    was = now;
  }
  check('it comes now and then, never on your own track, with a barrier behind it', bolts > 2 && mine === 0 && fenced >= bolts - 1, `${bolts} in ${9000 / 60} seconds, ${fenced} with barriers`);
  check('every frame of all that is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- The title page, and its menu -------------------------------------------
if (part === 'title') {
  const c = await start('build/points.bin', 12);
  c.frame();                                     // the first one is a part
  const w = watcher(c), go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) { c.frame(); w.look(); } }, tap = (b, ...more) => { go(3, b, ...more); go(3, ...more); };
  const state = () => c.peek('state'), opt = (bit) => (c.peek('options') >> bit) & 1, line = () => c.peek('wait'), look = () => c.peek('look');
  go(30);
  check('the cartridge starts on the title page, in the city by day', state() === 0 && look() === 0 && line() === 0);
  const seen = []; for (let i = 0; i < 7; i++) { tap(i === 2 ? 'select' : 'down'); seen.push(line()); } tap('up'); seen.push(line()); tap('up'); seen.push(line());
  check('down, or SELECT, goes through the menu and round, and up goes back', seen.join() === '1,2,3,4,5,0,1,0,5', seen.join());
  tap('up'); tap('right'); const a = opt(7); tap('left'); const b = opt(7);
  check('left and right change the contrast', a === 1 && b === 0);
  go(3, 'mono'); const m = opt(7); go(3); const n = opt(7);
  check('so does the colour switch', m === 1 && n === 0);
  go(3, 'mono'); tap('right', 'mono'); const over = opt(7); go(20, 'mono');
  check('and the menu can change it back with the switch left where it is', over === 0 && opt(7) === 0); go(3);
  tap('up'); tap('right');
  check('the sound can be turned off', opt(6) === 1 && line() === 3);
  tap('up'); tap('left'); const night = look(); tap('right');
  check('day and night change', night === 1 && look() === 0);
  tap('up'); const places = []; for (const d of ['right', 'right', 'right', 'right', 'right', 'left', 'left', 'left', 'left']) { tap(d); places.push(look()); }
  check('right and left change the place, and round', places.join() === '2,4,6,8,0,8,6,4,2', places.join());
  tap('down'); tap('right'); tap('up'); tap('right'); const kept = look(); tap('up'); tap('left');
  check('the time of day stays as it was, and on PLAY the stick goes to the places', kept === 5 && line() === 1 && look() === 3, `${kept} ${line()} ${look()}`);
  tap('fire'); check('the button starts a run there, from any line of the settings', state() === 1 && look() === 3);
  let noise = 0;
  const quiet = (n) => { noise = 0; for (let f = 0; f < n; f++) { if (state() === 2) { c.poke('state', 1); c.poke('kind', 0); } go(1, ...(state() && f % 40 < 2 ? ['up'] : [])); if (c.sound[0x19] || c.sound[0x1a]) noise++; } return noise === 0; };
  check('nothing is heard with the sound off', quiet(600));
  tap('select'); check('SELECT goes back to the title', state() === 0 && line() === 0 && look() === 3);
  tap('up'); tap('up'); tap('up'); tap('left'); check('the title page makes no sound', opt(6) === 0 && quiet(600));
  go(3, 'fire'); go(60, 'fire'); go(3);
  check('holding the button for one second does nothing', state() !== 0);
  c.poke('state', 2); c.poke('wait', 0); c.poke('again', 0); go(3); go(140, 'fire');
  check('holding it for two goes back to the title', state() === 0); go(60, 'fire');
  check('and stays there', state() === 0);
  go(3); go(3, 'reset'); go(3);
  check('RESET starts a run from the title', state() === 1);
  let odd = 0;
  for (let k = 0; k < 25; k++) { go(41 + k); if (state() === 1) { tap('select'); if (state() !== 0) odd++; } go(k); tap('fire'); if (state() !== 1) odd++; }
  check('to the title and back, over and over', odd === 0);
  check('every frame of all that is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- HOW TO PLAY, and the code that opens the manual ---------------------------
if (part === 'how') {
  const how = JSON.parse(fs.readFileSync('build/gen/how_pic.json', 'utf8'));
  const c = await start('build/points.bin', 12);
  c.frame();
  const w = watcher(c), go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) { c.frame(); w.look(); } }, tap = (b) => { go(3, b); go(3); };
  const state = () => c.peek('state'), code = () => c.peek('again'), line = () => c.peek('wait'), px = (x, y) => c.pixels[y * c.width + x] & 0xffffff;
  const words = () => { tap('up'); tap('fire'); };
  go(30); tap('up');
  check('one push up from PLAY is HOW TO PLAY', line() === 5 && c.peek('strip') === 29 && model.strips.length === 31);
  for (const b of ['fire', 'left', 'right']) { if (line() !== 5) tap('up'); tap(b); check(`${b} opens it`, state() === 3 && code() === 0); tap('fire'); check('  and the button goes back to PLAY', state() === 0 && line() === 0); }
  // Every dot of the page, against its picture. The odd strips are a line further down.
  words(); go(4);
  let top = -1; for (let y = 0; y < c.height && top < 0; y++) for (let x = 0; x < c.width; x++) if (px(x, y)) { top = y; break; }
  let wrong = 0; const inks = how.ink.map(() => new Set());
  for (let y = 0; y < 80; y++) for (let x = 0; x < 96; x++) {
    const odd = (x >> 3) & 1, v = px(32 + x, top + y * 2 + odd - 0), other = px(32 + x, top + y * 2 + 1 - odd);
    if (!!v !== (how.dots[y][x] === 'X') || other) wrong++;
    if (v) inks[y].add(v);
  }
  check('the page is as drawn, every dot of it', wrong === 0, `${wrong} wrong of 7680`);
  check('and each row has one colour', inks.every((s) => s.size <= 1) && new Set(inks.flatMap((s) => [...s])).size === 6, String(new Set(inks.flatMap((s) => [...s])).size));
  const still = c.pixels.slice(); go(1); check('it does not flicker', c.pixels.every((v, i) => v === still[i]));
  // The code.
  tap('down'); go(4);
  check('down shows the code', state() === 3 && code() === 1);
  c.save('build/code-screen.png');
  let up = 0; while (up < c.height && px(2, up) < 0xe00000) up++; const whiteTop = up; while (up < c.height && px(24, up)) up++; const left = 20;
  check('the code is in the middle', px(left, up) === 0 && px(left - 1, up) !== 0 && up - whiteTop >= 12, `${up - whiteTop} white lines above`);
  let bad = 0; how.code.forEach((r, y) => r.forEach((d, x) => { for (let i = 0; i < 6; i++) for (let k = 0; k < 4; k++) if ((px(left + x * 4 + k, up + y * 6 + i) === 0) !== d) bad++; }));
  check('every square of it is right', bad === 0, `${bad} dots wrong`);
  let edge = 0; for (let y = 0; y < c.height; y++) for (const x of [1, left - 2, left + 29 * 4 + 1, c.width - 2]) if (y >= up - 12 && y < up + 29 * 6 + 12 && px(x, y) !== px(1, up)) edge++;
  check('with white all round', edge === 0 && px(1, up) > 0xe0e0e0);
  const still2 = c.pixels.slice(); go(1); check('it does not flicker either', c.pixels.every((v, i) => v === still2[i]));
  try { const said = execFileSync('zbarimg', ['-q', '--raw', 'build/code-screen.png'], { encoding: 'utf8' }).trim(); check('a reader opens the address of the manual', said === how.address, said); } catch (e) { console.log('     no zbarimg here to read the code with'); }
  for (const b of ['fire', 'up', 'down', 'left', 'right']) { tap(b); if (state() !== 3 || code() !== 0) check(`${b} goes back from the code`, false); tap('down'); }
  tap('up'); check('anything goes back from the code to the page', state() === 3 && code() === 0);
  tap('up'); check('and from the page to the title', state() === 0 && line() === 0);
  words(); tap('down'); tap('select'); check('SELECT goes to the title from the code', state() === 0 && code() === 0);
  words(); tap('down'); go(3, 'reset'); go(3); check('RESET starts a run from the code', state() === 1 && code() === 0);
  // Nothing of the page is left behind in the picture of the game.
  tap('select'); words(); tap('fire'); tap('fire'); check('the button goes back, and then starts a run', state() === 1);
  let noise = 0; tap('select'); words(); for (let i = 0; i < 200; i++) { go(1); if (c.sound[0x19] || c.sound[0x1a]) noise++; } check('it is quiet', noise === 0);
  let odd = 0; for (let k = 0; k < 300; k++) { go(1 + random(3), ...['left', 'right', 'up', 'down', 'fire', 'select', 'mono', 'reset'].filter(() => random(5) === 0)); if (state() > 3 || code() > 1 || line() > 130) odd++; }
  check('any buttons at all do no harm', odd === 0);
  check('every frame of all that is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- The title page plays itself ------------------------------------------------
if (part === 'demo') {
  const c = await start('build/points.bin', 12);
  c.go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) c.frame(); };
  c.frame(); c.go(20 + 37 * Number(process.argv[3] ?? 0)); toPlace(c, Number(process.argv[3] ?? 0) % 5); c.press();
  c.poke('rnd', 1 + random(255)); c.poke('rnd2', random(256));   // other dice for each
  const w = watcher(c), did = { coins: 0, ramps: 0, bolts: 0, jumps: 0, moves: 0 };
  let hits = 0, struck = 0, before = null; const how = {}, now = () => ({ coins: c.peek('coins') + c.peek('stars'), ramps: c.peek('fly') > 0, bolts: c.peek('bolt') > 0, jumps: c.peek('jump') > 0, moves: c.peek('lane') });
  for (let f = 0; f < FRAMES; f++) {
    before = now(); c.frame(); w.look(); const a = now();
    for (const k of ['ramps', 'bolts', 'jumps']) if (a[k] && !before[k]) did[k]++;
    if (a.coins !== before.coins) did.coins++;
    if (a.moves !== before.moves) did.moves++;
    // The game lets the runner off here, so look for what would have been a crash.
    const kind = c.peek('kind'), z = c.peek('far'), h = c.peek('height');
    const on = [FENCE, TRAIN, SLOW].includes(kind) && z >= 11 && z < (kind === TRAIN ? 17 : 19) && Math.abs([41, 76, 111][c.peek('where')] - c.peek('runX')) < 14 && h < (kind === FENCE ? 4 : 12);
    if (on && !struck) { hits++; how[NAMES[kind]] = (how[NAMES[kind]] ?? 0) + 1; }
    struck = on;
  }
  check('the title page plays well on its own', did.coins > 15 && did.jumps > 3 && did.ramps > 1 && did.moves > 10 && c.peek('state') === 0, JSON.stringify(did));
  check('and does not run through things', hits <= 1, `${hits} hits in ${Math.round(FRAMES / 60)} seconds ${JSON.stringify(how)}`);
  check('every frame of it is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- Places, laps and speed ---------------------------------------------------
if (part === 'laps') {
  const c = await begun();
  const w = watcher(c), speed = () => c.peek('speed') + c.peek('speedLo') / 256;
  const starts = [speed()], ends = [], said = new Set(), laps = new Set();
  let before = speed(), level = 0, wrong = 0;
  for (let n = 0; n < 11; n++) {
    // The last few steps of a place, so that it does not take all day.
    c.poke('distLo', 0x97); const grown = 2 / 256 * 97;
    const v = Math.min(3, before + grown); c.poke('speed', Math.floor(v)); c.poke('speedLo', Math.round((v % 1) * 256));
    for (let f = 0; f < 200; f++) {
      if (c.peek('state') === 2) { c.poke('state', 1); c.poke('kind', 0); }
      const was = speed(); c.press(); c.frame(); w.look();
      const s = c.peek('strip'); if (c.peek('level') !== level) { level = c.peek('level'); ends.push(was); starts.push(speed()); before = speed(); said.clear(); }
      if (level > n) { if (s > 3 && c.peek('bolt') === 0 && c.peek('state') === 1) said.add(s); if (c.peek('distLo') === 6) break; }
    }
    const lap = (n + 1) % 5 === 0;
    const want = lap ? 5 + 5 + 1 + (n + 1) / 5 - 1 : 5 + (n + 1) % 5;
    if (lap) laps.add([...said].join());
    if ([...said].join() !== String(want)) { wrong++; console.log('    place', n + 1, 'said', [...said].join(), 'and not', want); }
  }
  const f = (a) => a.map((x) => x.toFixed(2)).join(' ');
  check('each place starts faster than the last one did, until it cannot', starts.every((x, i) => !i || x > starts[i - 1] || x === 2.625), f(starts));
  check('and slower than the last one ended', ends.every((x, i) => starts[i + 1] < x), f(ends));
  check('it never goes over the top speed', Math.max(...ends, ...starts) <= 3.01 && Math.max(...ends) > 2.95);
  check('a new place says its name, and every fifth one is a lap', wrong === 0 && laps.size === 2);
  // The far end: more than a thousand.
  c.poke('distHi', 0x12); c.poke('distLo', 0x34); c.poke('coins', 0x07); c.poke('state', 2); c.poke('wait', 0); c.poke('again', 0);
  const shown = new Set();
  for (let i = 0; i < 300; i++) { c.press(); c.frame(); w.look(); if (i > 3 && (c.peek('frame') & 63) > 3) shown.add([0, 2, 4, 6, 8, 10].map((k) => c.peek('digit', k) / 8).join()); }
  check('at the end of a very long run the whole distance is shown by turns', [...shown].sort().join(' ') === '0,7,10,2,3,4 11,11,1,2,3,4', [...shown].join(' '));
  c.go(3, 'reset'); c.go(3);
  check('a new run is slow again', speed() < 1.3 && c.peek('level') === 0);
  check('every frame of all that is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- Without telling colours apart --------------------------------------------
if (part === 'contrast') {
  const c = await begun();
  const light = (v) => { const f = (x) => { x = (x & 255) / 255; return x <= 0.03928 ? x / 12.92 : ((x + 0.055) / 1.055) ** 2.4; }; return 0.2126 * f(v) + 0.7152 * f(v >> 8) + 0.0722 * f(v >> 16); };
  const ratio = (a, b) => (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05);
  // The brightness of a thing's picture against the ground right beside it.
  const worst = {};
  for (const plain of [0, 1]) for (let p = 0; p < 5; p++) for (let night = 0; night < 2 - plain; night++) {
    toPlace(c, p, night); c.poke('options', plain ? 0x88 : 8); c.put(); c.go(4);
    for (const kind of [COIN, FENCE, TRAIN, SLOW, RAMP, BOLT]) for (const far of [40, 60]) {
      c.poke('state', 2); c.poke('wait', 200); c.poke('runX', 41); c.poke('lane', 0); c.poke('rails', 3); c.poke('bendNow', 10); c.poke('bendTo', 10);
      c.put([kind, 2, far]); c.go(4);
      const feet = model.rowOf[far], pic = model.pictures[p][NAMES[kind]][model.sizeOf[feet]], mid = model.centre + model.spread[feet];
      let best = 0;
      for (let r = 0; r < pic.rows.length; r++) { const y = c.trackTop + 2 + (64 - feet - r) * 2 - 1; const g = light(c.pixels[y * c.width + 150]); for (let x = mid - pic.half; x < mid + pic.half; x++) best = Math.max(best, ratio(light(c.pixels[y * c.width + x]), g)); }
      const name = plain ? 'contrast' : 'colour'; if (!(worst[name]?.[0] <= best)) worst[name] = [best, `${NAMES[kind]} in the ${model.places[p]}${night ? ' at night' : ''}`];
    }
  }
  check('with more contrast, everything stands out from the ground by brightness alone', worst.contrast[0] >= 3, `least ${worst.contrast[0].toFixed(1)}, the ${worst.contrast[1]}; in colour ${worst.colour[0].toFixed(1)}, the ${worst.colour[1]}`);
  // The warning.
  const seen = new Set();
  toPlace(c, 0); c.poke('options', 8); c.poke('state', 1); c.poke('wait', 0); c.put(); c.poke('pending', 1); c.poke('gap', 250); c.poke('runLane', 2);
  for (let i = 0; i < 40; i++) { c.go(1); if (i > 2) { const y = c.trackTop + 80; let v = 0, l = -1; for (let x = 100; x < 140; x++) { const k = c.pixels[y * c.width + x]; if (k !== c.pixels[y * c.width + 150]) v = k; } l = light(v); seen.add(l.toFixed(3)); } }
  const [lo, hi] = [Math.min(...seen), Math.max(...seen)].map(Number);
  check('the warning rail goes dark and light as well as red', ratio(lo, hi) > 4.5, `${ratio(lo, hi).toFixed(1)} to 1`);
}

// --- The report of a run -----------------------------------------------------
if (part === 'report') {
  const R = JSON.parse(fs.readFileSync('build/gen/report.json', 'utf8')), dice = Number(process.argv[3] ?? 0);
  const c = await begun(), w = watcher(c), go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) { c.frame(); w.look(); } }, tap = (b) => { go(3, b); go(3); };
  const px = (x, y) => c.pixels[y * c.width + x] & 0xffffff, STAT = 0xf066, stat = (i) => c.peek(STAT + 128 + i), set = (v) => v.forEach((x, i) => c.poke(STAT, x, i));
  const BCD = (v) => parseInt(String(v), 16);
  if (dice === 0) {
    // What is counted. Things are put in the runner's way, and what they do is counted here as well.
    check('a new run has counted nothing', Array.from({ length: 26 }, (_, i) => stat(i)).every((v) => v === 0));
    const quiet = () => { c.poke('runLeft', 0); c.poke('pending', 0); c.poke('gap', 250); }, meet = (kind, n = 30, ...more) => { quiet(); c.put([kind, c.peek('lane'), 40], ...more); go(n); quiet(); };
    for (let i = 0; i < 12; i++) meet(COIN);
    check('twelve coins', stat(0) === 12 && stat(10) === 0x12, `${stat(0)} in the first place, ${stat(10).toString(16)} in all`);
    c.poke('level', 3); for (let i = 0; i < 3; i++) meet(COIN); c.poke('level', 12); meet(COIN); c.poke('level', 0);
    check('each in its own place, and the later ones only in all', stat(3) === 3 && stat(10) === 0x16 && Array.from({ length: 10 }, (_, i) => stat(i)).reduce((a, b) => a + b) === 15);
    c.poke(STAT, 0x99, 10); c.poke(STAT, 0x99, 11); c.poke(STAT, 0x20, 12); meet(COIN); check('a hundred more is carried over', stat(10) === 0 && stat(12) >> 4 === 3, stat(12).toString(16));
    c.poke(STAT, 0x99, 10); c.poke(STAT, 0x90, 12); meet(COIN); check('and 999 is the most', stat(10) === 0x99 && stat(12) >> 4 === 9, stat(12).toString(16));
    meet(BOLT); check('a bolt', stat(13) === 1); c.poke('bolt', 0);
    c.put([RAMP, c.peek('lane'), 40], [AIRCOIN, c.peek('lane'), 76]); go(90); check('a ramp with coins in the air', stat(14) === 1 && stat(15) === 0);
    c.poke('fly', 0); c.poke('height', 0); quiet(); go(5);
    c.put([RAMP, c.peek('lane'), 40], [COIN, c.peek('lane'), 76]); go(90); check('and one with coins on the track', stat(14) === 1 && stat(15) === 1); c.poke('fly', 0); go(5);
    for (let i = 0; i < 3; i++) { quiet(); c.put(); go(3, 'fire'); go(40); }
    check('three jumps', stat(16) === 3, String(stat(16)));
    c.poke(STAT, 0x99, 16); quiet(); c.put(); go(3, 'fire'); go(40); check('and 99 is the most', stat(16) === 0x99);
    // Coins that come along, counted as they appear.
    c.poke(STAT, 0, 11); c.poke(STAT, 0, 12); let seen = 0, before = [0, 0, 0, 0]; c.poke('gap', 1); c.poke('distLo', 0x05);
    for (let f = 0; f < 1500; f++) {
      const k = [0, 1, 2, 3].map((i) => (c.peek('kind', i) ? c.peek('far', i) : 0)), top = Math.max(...k), was = Math.max(...before);
      const n = k.findIndex((v) => v === top); if (top > was && top > 100 && [COIN, AIRCOIN].includes(c.peek('kind', n))) seen++;
      before = k; if (c.peek('distLo') > 0x40) c.poke('distLo', 0x05);
      const near = [0, 1, 2, 3].filter((i) => c.peek('kind', i) && c.peek('far', i) < 70).map((i) => c.peek('where', i)), free = [0, 1, 2].find((l) => !near.includes(l)) ?? 1; c.poke('lane', free); c.poke('runX', [41, 76, 111][free]);
      go(1);
    }
    check('and the coins that came along', seen > 15 && parseInt(stat(11).toString(16), 10) === seen, `${seen}, and it says ${stat(11).toString(16)}`);
    // Crashes.
    const hits = [[SLOW, 0x0157], [FENCE, 0x0203], [TRAIN, 0x3999], [SLOW, 0x0010], [FENCE, 0x0500]]; c.poke('stars', 3);
    for (const [n, [kind, far]] of hits.entries()) {
      c.poke('stars', n < 4 ? 1 : 0); c.poke('distHi', far >> 8); c.poke('distLo', far & 255); c.poke('level', parseInt((far >> 8).toString(16), 10)); quiet(); c.put([kind, c.peek('lane'), kind === TRAIN ? 34 : 24]); go(14); if (c.peek('state') !== 2) go(10);
      if (n < 4) go(60);
    }
    check('five crashes', (stat(17) & 15) === 5 && stat(17) >> 4 === 1, stat(17).toString(16));
    check('and where the first four were', Array.from({ length: 8 }, (_, i) => stat(18 + i)).join() === [1, 0x35, 2, 0x10, 31, 0x29, 0, 0x31].join(), Array.from({ length: 8 }, (_, i) => stat(18 + i).toString(16)).join());
    go(60); check('that was the end of the run', c.peek('state') === 2 && c.peek('wait') === 0);
    tap('down'); check('down opens the report', c.peek('state') === 4 && c.peek('again') === 0);
    tap('down'); go(12); check('and down again its code', c.peek('state') === 4 && c.peek('again') === 1 && c.peek('qStage') === 128);
    for (const b of ['fire', 'up', 'down', 'left', 'right']) { tap(b); if (c.peek('state') !== 4 || c.peek('again') !== 0) check(`${b} goes back from the code`, false); tap('down'); go(6); }
    tap('left'); check('anything goes back from the code to the report', c.peek('state') === 4 && c.peek('again') === 0);
    for (const b of ['up', 'left', 'right']) { tap(b); if (c.peek('state') !== 0) check(`${b} goes to the title`, false); c.poke('state', 2); c.poke('wait', 0); go(3); tap('down'); }
    tap('up'); check('and from the report to the title', c.peek('state') === 0);
    // Nothing of it is left in the picture of the game: the ground and the skyline are the ones of a run that never saw it.
    const scene = async (visit) => {
      const d = await begun(), g = (n, ...b) => { d.press(...b); for (let i = 0; i < n; i++) d.frame(); }; toPlace(d, 3); g(4); d.poke('state', 2); d.poke('wait', 0); g(4);
      await visit(d, g); g(3, 'reset');
      return (n) => { const out = []; for (let i = 0; i < n; i++) { out.push([...Array(65)].map((_, k) => d.peek(0xf080 + k)).join() + '|' + [...Array(18)].map((_, k) => d.peek('skyline', k)).join('')); g(1); } return { out, d }; };
    };
    const looks = async (visit) => { const f = await scene(visit); return f(8); };
    const colours = (t) => new Set(t.split('|')[0].split(',')), plain = await looks(async () => {}), known = new Set(plain.out.flatMap((t) => [...colours(t)]));
    for (const [name, visit] of [['the report', async (d, g) => { g(3, 'down'); g(9); }], ['its code', async (d, g) => { g(3, 'down'); g(3); g(3, 'down'); g(20); }], ['half a code', async (d, g) => { g(3, 'down'); g(3); g(1, 'down'); g(1); }]]) {
      const v = await looks(visit), odd = v.out.flatMap((t) => [...colours(t)]).filter((x) => !known.has(x));
      check(`after ${name} a run starts with the ground and the skyline as they were`, v.d.peek('state') === 1 && odd.length === 0 && v.out.at(-1).split('|')[1].length === plain.out.at(-1).split('|')[1].length, odd.length ? `odd colours ${odd}` : '');
    }
  } else {
    // Any run at all: every dot of its page, and its code, against sums done here.
    const LET = '0123456789ABCDEFGHIJKLMNOPQRSTUV', rnd = (n) => { seedR = (seedR * 1103515245 + 12345) % 2147483648; return Math.floor(seedR / 65536) % n; }; let seedR = dice * 7919;
    let wrong = 0, dots = 0, codes = 0, flicker = 0; const links = [];
    for (let run = 0; run < 8; run++) {
      const most = run === 0, none = run === 1, n = (k) => (most ? k - 1 : none ? 0 : rnd(k)), place = n(5), kind = 1 + n(3), crashes = none ? 1 : 1 + n(15), far = n(10000), coins = n(1000), seen = n(1000), jumps = n(100), bolts = n(16), ramps = n(16), decoys = n(8), chosen = n(10);
      const st = [...Array.from({ length: 10 }, () => n(64)), BCD(coins % 100), BCD(seen % 100), Math.floor(coins / 100) << 4 | Math.floor(seen / 100), bolts, ramps, decoys, BCD(jumps), kind << 4 | crashes, ...Array.from({ length: 4 }, () => [n(32), (1 + n(3)) << 4 | n(10)]).flat()];
      set(st); for (const [k, v] of Object.entries({ state: 2, wait: 0, place, chosen, distHi: BCD(Math.floor(far / 100)), distLo: BCD(far % 100) })) c.poke(k, v);
      go(3); tap('down'); c.poke('frame', run % 2 ? 0x80 : 0); go(3);
      const num = (v, wide) => String(v).padStart(wide, ' ').split('').map((d) => R.figures[d === ' ' ? 10 : Number(d)]);
      const row = (label, v, wide) => { const p = [...(label ? [R.texts[label]] : []), ...num(v, wide)]; return p[0].map((_, r) => p.map((q) => q[r]).join('')); };
      const farRow = R.texts.FAR.map((t, r) => t.slice(0, 16) + num(far, 4).map((q) => q[r]).join(''));
      const want = [R.texts['YOUR RUN'], farRow, row('COINS', coins, 3), row('STARS', crashes - 1, 3), row('JUMPS', jumps, 3), row('RaMPS', ramps + decoys, 3), row('BOLTS', bolts, 3), R.texts['ENDED BY'], R.texts[R.names[place][kind - 1]], R.texts[run % 2 ? 'DOWN: CODE' : 'FIRE: RUN']];
      let top = 0; while (top < c.height && ![...Array(160)].some((_, x) => px(x, top))) top++;
      const first = Math.min(...want[0].map((t) => t.indexOf('X')).filter((x) => x >= 0)); let left = 0; while (![...Array(14)].some((_, y) => px(left, top + y))) left++; left -= first;
      for (const [k, rows] of want.entries()) for (let y = 0; y < 18; y++) for (let x = 0; x < 160; x++) { const lit = y < 14 && x >= left && x < left + 48 && rows[y >> 1][x - left] === 'X'; dots++; if ((px(x, top + k * 18 + y) !== 0) !== lit) wrong++; }
      const still = c.pixels.slice(); go(1); if (!c.pixels.every((v, i) => v === still[i])) flicker++;
      if (run === 3) c.save(`build/report-${dice}.png`);
      // The code.
      tap('down'); go(6); c.save(`build/report-code-${dice}.png`);
      const all = [...st, R.edition << 4 | chosen, BCD(Math.floor(far / 100)), BCD(far % 100)], bits = all.map((v, i) => v.toString(2).padStart(R.fields[i], '0')).join('');
      const v = bits.match(/.{5}/g).map((t) => parseInt(t, 2)), sum = v.reduce((a, x) => (5 * a + x) & 31, 0), link = 'T' + [...v, sum].map((x) => LET[x]).join('');
      let said = ''; try { said = execFileSync('zbarimg', ['-q', '--raw', `build/report-code-${dice}.png`], { encoding: 'utf8' }).trim(); } catch (e) { said = String(e.message).slice(0, 80); }
      if (bits.length !== 175 || said !== `${R.site}#${link}`) { codes++; console.log('    ', said, link); } links.push(link);
      tap('up'); tap('up');
    }
    check('eight pages, every dot of them as it should be', wrong === 0 && dots > 200000, `${wrong} wrong of ${dots}`);
    check('none of them flickers', flicker === 0);
    check('eight codes, and a reader finds the right report in each', codes === 0, links[2]);
  }
  check('every frame of all that is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- Is there time to spare? ----------------------------------------------------
if (part === 'time') {
  const c = await begun();
  const least = { above: 9999, below: 9999, rows: 9999 }, tight = [];
  let set = 0, ticks = 0, first = false;
  c.hook((what, v, clock) => {
    if (what === 'set') { set = clock; ticks = v; first = true; return; }
    if (!first) return;
    first = false;
    // The report's page has a short timer of its own for every row.
    const phase = ticks > 40 ? 'above' : ticks > 10 ? 'below' : 'rows', left = ticks * 64 - (clock - set) / 3;
    if (phase === 'above' && left < 220) tight.push(`${Math.round(left)}: state ${c.peek('state')}, frame ${c.peek('frame') & 3}, kinds ${[0, 1, 2, 3].map((i) => c.peek('kind', i) + '@' + c.peek('far', i))}, sound ${c.peek('snd')} ${c.peek('sndTime')}, run ${c.peek('runLeft')}, pending ${c.peek('pending')}, gap ${c.peek('gap')}, fly ${c.peek('fly')}, dist ${c.peek('distLo').toString(16)}`);
    least[phase] = Math.min(least[phase], left);
  });
  // As fast as it gets, late in a run, in every place; and the title page, with the
  // stick going every way at once.
  for (let f = 0; f < FRAMES * 1.6; f++) {
    if (f > FRAMES) {
      if (c.peek('state')) { c.press(); c.frame(); c.press('select'); c.frame(); c.poke('rnd', 1 + random(255)); }
      if (f % 7 === 0) c.press(...['left', 'right', 'up', 'down', 'select', 'mono'].filter(() => random(4) === 0));
      c.frame();
      continue;
    }
    if (f % 9 === 0) c.press(...['left', 'right', 'up'].filter(() => random(4) === 0));
    if (c.peek('state') === 2 && random(3)) { c.poke('state', 1); c.poke('kind', 0); c.poke('wait', 0); }
    if (f % 50 === 0) { c.poke('level', random(12)); c.poke('speed', 3); c.poke('speedLo', 0); c.poke('distHi', 0x10 + random(16)); }
    if (f % 97 === 0) { c.poke('bolt', random(2) ? 149 : 0); c.poke('options', [8, 0x48, 0x88][random(3)]); }
    if (f % 211 === 0) c.poke('distLo', [0x98, 0x48][random(2)]);
    c.frame();
  }
  // And HOW TO PLAY, and its code.
  c.press('select'); c.frame(); c.press(); c.frame(); c.poke('state', 3);
  for (let f = 0; f < 200; f++) { c.poke('again', f >> 5 & 1); c.frame(); }
  // And the report, and its code.
  c.poke('state', 4); c.poke('again', 0);
  for (let f = 0; f < 200; f++) { if (f % 32 === 0) { c.poke('again', f >> 5 & 1); c.poke('qStage', 0); } c.frame(); }
  if (process.argv[4]) console.log(tight.sort((a, b) => parseInt(a) - parseInt(b)).slice(0, 14).join('\n'));
  check('there is time to spare on every frame', least.above > 100 && least.below > 100 && least.rows > 60, `least ${Math.round(least.above)} cycles before the picture, ${Math.round(least.below)} after`);
}

// --- What comes after a ramp ------------------------------------------------
if (part === 'ramps') {
  const c = await begun();
  c.poke('state', 0); c.put(); c.poke('gap', 5);        // the start screen: nobody to crash
  const after = { [COIN]: 0, [AIRCOIN]: 0 };
  let was = 0;
  for (let f = 0; f < 9000; f++) {
    c.poke('speed', 3); c.poke('speedLo', 0);
    c.frame();
    const last = [3, 2, 1, 0].find((i) => c.peek('kind', i)) ?? 0, ramp = c.peek('kind', last) === RAMP && c.peek('far', last) > 140;
    if (ramp && !was) after[c.peek('runKind')]++;
    was = ramp;
  }
  const n = after[COIN] + after[AIRCOIN], share = after[AIRCOIN] / n;
  check('about two ramps in three have their coins in the air', n > 20 && share > 0.45 && share < 0.87, `${after[AIRCOIN]} of ${n}`);
}

// --- Runs of coins ----------------------------------------------------------
if (part === 'coins') {
  const c = await begun();
  // What comes along, for a runner who cannot be stopped.
  const runs = [];
  let was = 0, run = null;
  for (let f = 0; f < 9000; f++) {
    c.poke('speed', 3); c.poke('speedLo', 0); c.poke('distLo', 0x10); c.poke('coins', 0);
    if (c.peek('state') === 2) { c.poke('state', 1); c.poke('kind', 0); }
    c.frame();
    const last = [3, 2, 1, 0].find((i) => c.peek('kind', i)) ?? 0, far = c.peek('far', last), kind = c.peek('kind', last);
    if (far > 142 && far > was) { if ([COIN, AIRCOIN].includes(kind)) { run ??= { kind, lanes: [] }; run.lanes.push(c.peek('where', last)); if (c.peek('runLeft') === 0) { runs.push(run); run = null; } } else { if (run) runs.push(run); run = kind === RAMP ? { kind: 0, lanes: [], ramp: true } : null; } }
    was = far;
  }
  const loose = runs.filter((r) => !r.ramp && r.lanes.length > 2);
  const text = (r) => r.lanes.join('');
  const straight = loose.filter((r) => r.kind === COIN && new Set(r.lanes).size === 1), hops = loose.filter((r) => r.kind === AIRCOIN);
  const zigzag = loose.filter((r) => r.kind === COIN && new Set(r.lanes).size === 2), sweep = loose.filter((r) => new Set(r.lanes).size === 3);
  check('coins come straight, in zigzags, in sweeps and in hops', [straight, zigzag, sweep, hops].every((l) => l.length > 0), `${straight.length} straight, zigzags ${zigzag.map(text).join(' ')}, sweeps ${sweep.map(text).join(' ')}, hops ${hops.map(text).join(' ')}`);
  check('no coin is off the tracks or two tracks from the one before', runs.every((r) => r.lanes.every((l, i) => l <= 2 && (!i || Math.abs(l - r.lanes[i - 1]) <= 1))));
  check('hops stay on one track', hops.every((r) => new Set(r.lanes).size === 1));
}

// --- Can they be collected? --------------------------------------------------
if (part === 'patterns') {
  const c = await begun();
  const again = () => { c.go(3, 'reset'); c.go(3); };
  for (const [speed, lo, name] of [[1, 0x40, 'the slowest'], [3, 0, 'the fastest']]) {
    const step = speed + lo / 256;
    for (const [mask, start, lanes, what] of [[1, 0, '01010', 'a zigzag'], [0x81, 0, '01210', 'a sweep']]) {
      again(); c.poke('speed', speed); c.poke('speedLo', lo); c.put(); c.go(2);   // two frames for the speed to count
      // The game lays them out itself.
      c.poke('runKind', COIN); c.poke('runMask', mask); c.poke('runLane', start); c.poke('runLeft', 5); c.poke('gap', 2);
      const seen = [];
      let held = 0, before = 0;
      for (let f = 0; f < 420 / step; f++) {
        // Go to the track of the nearest coin that has not gone by.
        const next = [0, 1, 2, 3].map((i) => ({ k: c.peek('kind', i), w: c.peek('where', i), z: c.peek('far', i) })).find((t) => t.k === COIN && t.z > 12);
        const lane = c.peek('lane'), b = [];
        if (held) held--; else if (next && next.w !== lane) { b.push(next.w > lane ? 'right' : 'left'); held = 2; }
        c.press(...b); c.frame();
        if (c.peek('coins') > before) { before = c.peek('coins'); seen.push(c.peek('lane')); }
        if (c.peek('runLeft') === 0 && c.peek('gap') < 60) c.poke('gap', 250);
      }
      check(`${what} can be collected at ${name} speed`, seen.join('') === lanes, `on tracks ${seen.join('')}`);
    }
    for (const repeated of [true, false]) {
      again(); c.poke('speed', speed); c.poke('speedLo', lo); c.put(); c.go(2);   // two frames for the speed to count
      c.poke('runKind', AIRCOIN); c.poke('runMask', 0x40); c.poke('runLane', 1); c.poke('runLeft', 4); c.poke('gap', 2);
      let jumps = 0;
      for (let f = 0; f < 600 / step; f++) {
        const next = [0, 1, 2, 3].map((i) => ({ k: c.peek('kind', i), z: c.peek('far', i) })).find((t) => t.k === AIRCOIN && t.z > 14);
        const now = next && next.z < 15 + step * 13 && c.peek('jump') === 0 && (repeated || !jumps) && f % 2 === 0;
        if (now) jumps++;
        c.press(...(now ? ['up'] : [])); c.frame();
        if (c.peek('runLeft') === 0 && c.peek('gap') < 60) c.poke('gap', 250);
      }
      if (repeated) check(`four hops take four jumps at ${name} speed`, c.peek('coins') === 4 && jumps === 4, `${c.peek('coins')} coins, ${jumps} jumps`);
      else check(`and one jump gets only one at ${name} speed`, c.peek('coins') === 1, `${c.peek('coins')} coins`);
    }
  }
}

// --- Stars, and the strip at the bottom -------------------------------------
if (part === 'stars') {
  const c = await begun();
  const w = watcher(c);
  // Finds one of the strips on the screen, dot by dot.
  const shows = (n) => {
    const want = model.strips[n], y0 = c.trackTop + 130;
    const on = (x, y) => (c.pixels[y * c.width + x] & 0xffffff) !== 0;
    if (n === 0) { for (let y = y0 + 1; y < y0 + 12; y++) for (let x = 0; x < 160; x++) if (on(x, y)) return false; return true; }
    for (let dy = 0; dy < 6; dy++) for (let x0 = 40; x0 < 80; x0++) {
      let same = true;
      for (let r = 0; r < 8 && same; r++) for (let x = 0; x < 48; x++) if (on(x0 + x, y0 + dy + r) !== (want[r][x] === 'X')) { same = false; break; }
      if (same) return true;
    }
    return false;
  };
  const go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) { c.frame(); w.look(); } };
  const dist = () => c.peek('distHi') * 256 + c.peek('distLo');
  check('a run starts with no stars', c.peek('stars') === 0 && shows(0));
  for (const n of [1, 2, 3]) {
    c.poke('coins', 0x49); c.put([COIN, 1, 40]); go(30);
    check(`50 coins make star ${n}, and the count starts again`, c.peek('stars') === n && c.peek('coins') === 0 && shows(n));
  }
  c.poke('coins', 0x49); c.put([COIN, 1, 40]); go(30);
  check('with three stars the coins stay at 49', c.peek('stars') === 3 && c.peek('coins') === 0x49);
  for (const n of [2, 1, 0]) {
    const far = dist();
    c.put([SLOW, 1, 40], [FENCE, 1, 100]); go(35);
    const down = c.peek('state') === 2 && c.peek('stars') === n && shows(n);
    go(50);
    check(`a crash spends a star and the run goes on, ${n} left`, down && c.peek('state') === 1 && dist() >= far && c.peek('coins') === 0x49);
  }
  c.put([SLOW, 1, 40]); go(35);
  check('a crash with no stars says GAME OVER', c.peek('state') === 2 && (c.poke('frame', 0), go(3), shows(4)));
  c.poke('frame', 0x40); go(3); check('by turns with REPORT', shows(30));
  go(200); c.poke('frame', 0); go(3);
  check('and it stays that way until you do something', c.peek('state') === 2 && shows(4));
  go(3, 'fire'); go(3);
  check('then a new run starts with no stars', c.peek('state') === 1 && c.peek('stars') === 0 && c.peek('coins') === 0 && shows(0));
  c.poke('state', 2); c.poke('wait', 0); go(3); go(3, 'left'); go(3); check('then the stick goes to the title, on PLAY', c.peek('state') === 0 && c.peek('wait') === 0 && shows(17));
  for (let i = 0; i < model.places.length; i++) { go(3, 'right'); go(3); check(`the menu says ${model.places[c.peek('place')].toUpperCase()}`, (c.poke('frame', 0), go(3), shows(18 + c.peek('place')))); }
  check('every frame of all that is 262 lines', w.ok(), JSON.stringify(w.seen));
}

// --- The rails, on every line, in every bend ------------------------------
if (part === 'rails') {
  const c = await begun();
  c.go(60);
  let wrong = 0, looked = 0;
  for (let bend = 0; bend <= 20; bend++) {
    c.put(); c.poke('rails', Number(process.argv[3] ?? 3)); c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 20); c.poke('nightAt', 0);
    c.go(3);
    const start = c.trackTop;
    for (let row = 63; row > 40; row--) {
      for (const lane of [-1, 0, 1]) {
        const x = model.centre + model.bend[bend][row] + lane * model.spread[row];
        // The second line of the row, where all three have been moved.
        const line = start + (64 - row) * 2 + 1;
        const at = (n) => c.pixels[line * c.width + n];
        const ground = at(12);
        looked++;
        const seen = [-1, 0, 1, 2, 3].filter((d) => at(x + d) !== ground);
        if (!seen.includes(0) || !seen.includes(1)) { wrong++; if (wrong < 6) console.log('    bend', bend - 10, 'row', row, 'lane', lane, 'seen at', seen.join()); }
      }
    }
  }
  check(`the rails are where the model says, in all 21 bends, drawn the way ${c.peek('rails')}`, wrong === 0 && c.peek('rails') === Number(process.argv[3] ?? 3), `${looked} places, ${wrong} wrong`);
}

// --- Everything looks like its picture, and stands on its track -------------
if (part === 'things') {
  const c = await begun();
  const place = Number(process.argv[3] ?? 0);
  toPlace(c, place); c.go(70);
  let wrong = 0, looked = 0, worst = 0;
  const TRACK = c.trackTop;
  // What each colour number looks like, from what is seen where it should be.
  const seenAs = new Map();
  for (const bend of [0, 5, 10, 15, 20]) for (const kind of [COIN, FENCE, TRAIN, SLOW, RAMP, AIRCOIN, BOLT]) for (const where of [0, 1, 2]) for (const far of [24, 30, 45, 70, 100, 140]) {
    c.poke('state', 2); c.poke('wait', 200);            // after a crash nothing moves
    c.poke('runX', where === 0 ? 111 : 41); c.poke('lane', where === 0 ? 2 : 0);
    c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 20);
    c.put([kind, where, far]);
    c.go(4);
    const row = model.rowOf[far], size = model.sizeOf[row], pic = model.pictures[place][NAMES[kind]][size];
    const lift = kind === AIRCOIN ? model.lift[size] : 0;
    const mid = model.centre + model.bend[bend][row] + (where - 1) * model.spread[row];
    // Try the picture a little to each side, and see where it fits best.
    let best = [99999, 0], dots = 0;
    for (let dx = -3; dx <= 3; dx++) {
      let bad = 0; dots = 0;
      const colours = new Map();
      pic.rows.forEach(([shape, colour], up) => {
        const y = TRACK + (64 - (row + lift + up)) * 2 + 1;
        if (y < TRACK || y >= TRACK + 128) return;
        [...shape].forEach((ch, col) => {
          if (ch !== 'X') return;
          for (let d = 0; d < pic.scale; d++) {
            const x = mid - pic.half + dx + col * pic.scale + d;
            if (x < 9 || x > 159) continue;
            dots++;
            const v = c.pixels[y * c.width + x] & 0xffffff;
            if (!colours.has(colour)) colours.set(colour, new Map());
            colours.get(colour).set(v, (colours.get(colour).get(v) ?? 0) + 1);
          }
        });
      });
      // Each colour number should look the same everywhere, and like nothing else.
      const used = new Set();
      for (const [colour, m] of colours) {
        const total = [...m.values()].reduce((a, b) => a + b, 0), [v, n] = [...m].sort((a, b) => b[1] - a[1])[0];
        bad += total - n;
        if (seenAs.has(colour) && seenAs.get(colour) !== v) bad += n;
        used.add(v);
      }
      if (bad < best[0] || (bad === best[0] && Math.abs(dx) < Math.abs(best[1]))) best = [bad, dx, colours];
    }
    looked++; worst = Math.max(worst, Math.abs(best[1]));
    for (const [colour, m] of best[2] ?? []) if (!seenAs.has(colour) && m.size === 1) seenAs.set(colour, [...m.keys()][0]);
    if (best[0] > dots * 0.12 || !dots) { wrong++; if (wrong < 8) console.log('    ', NAMES[kind], kind, 'track', where, 'far', far, 'bend', bend - 10, `${best[0]} of ${dots} dots wrong`); }
  }
  check(`everything looks like its picture and stands on its track: ${model.places[place]}`, wrong === 0 && seenAs.size > 8, `${looked} looked at, ${wrong} wrong, worst ${worst} dots out`);
}

// --- No stray colours beside a train ---------------------------------------
if (part === 'colours') {
  const c = await begun();
  const place = Number(process.argv[3] ?? 0);
  toPlace(c, place); c.go(70);
  let wrong = 0, looked = 0;
  for (const bend of [0, 5, 10, 15, 20]) for (const where of [0, 1, 2]) for (const far of [40, 60, 90, 130]) {
    // The runner is on the train's track, behind it, and out of the way.
    c.poke('state', 2); c.poke('wait', 200); c.poke('rails', where + 1); c.poke('runX', [41, 76, 111][where]); c.poke('lane', where);
    c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 20);
    c.put([TRAIN, where, far]); c.go(4);
    const line = (row) => c.trackTop + 2 + (64 - row) * 2;
    const feet = model.rowOf[far], high = model.pictures[place].fast[model.sizeOf[feet]].rows.length;
    const steel = c.pixels[line(62) * c.width + model.centre + model.bend[bend][62]];
    for (let row = feet + 1; row < Math.min(feet + high, 60); row++) for (const lane of [0, 1, 2]) {
      if (lane === where) continue;
      const x = model.centre + model.bend[bend][row] + (lane - 1) * model.spread[row];
      // Not where the train itself is in front of the rail.
      const mid = model.centre + model.bend[bend][feet] + (where - 1) * model.spread[feet];
      if (Math.abs(x - mid) < 20) continue;
      looked++;
      const seen = [x - 1, x].map((n) => c.pixels[(line(row) - 1) * c.width + n]);
      if (!seen.includes(steel)) { wrong++; if (wrong < 8) console.log('    train on', where, 'far', far, 'bend', bend - 10, 'row', row, 'rail', lane, seen.map((v) => (v & 0xffffff).toString(16)).join()); }
    }
  }
  check(`the other two rails keep their colour beside a train: ${model.places[place]}`, wrong === 0 && looked > 300, `${looked} places, ${wrong} wrong`);
}

// --- Somebody with ordinary reactions --------------------------------------
// They act on what was on the screen 24 frames ago, which is 0.4 seconds, and
// they do not know a train is there until its rail flashes.
if (part === 'slow') {
  const c = await begun();
  const past = [];
  const bolted = Number(process.argv[3] ?? 1) > 2;
  let hit = 0, trains = 0, before = 0, fences = 0, soonest = 999;
  for (let f = 0; f < FRAMES; f++) {
    // Always at full speed, which is the hardest it gets.
    c.poke('speed', 3); c.poke('speedLo', 0);
    if (bolted) c.poke('bolt', 100);
    if (c.peek('state') === 2) { if (c.peek('kind') === TRAIN) hit++; else fences++; c.poke('state', 1); c.put(); c.poke('gap', 30); past.length = 0; }
    const kinds = [0, 1, 2, 3].map((i) => ({ kind: c.peek('kind', i), where: c.peek('where', i), far: c.peek('far', i) }));
    const train = kinds.find((t) => t.kind === TRAIN);
    const flashing = train ? train.where : c.peek('pending') ? c.peek('runLane') : -1;
    if (train && !before) trains++;
    before = train ? 1 : 0;
    past.push({ flashing, fence: kinds.find((t) => (t.kind === FENCE || t.kind === SLOW) && t.far > 17) });
    const then = past.length > 24 ? past.shift() : null;
    const buttons = [], lane = c.peek('lane');
    if (then && f % 12 < 2) {
      if (then.flashing === lane) buttons.push(lane === 0 ? 'right' : lane === 2 ? 'left' : random(2) ? 'left' : 'right');
      else if (then.fence?.where === lane) { const to = lane === 1 ? (then.flashing === 0 ? 2 : 0) : 1; if (to !== then.flashing) buttons.push(to > lane ? 'right' : 'left'); }
    }
    c.press(...buttons); c.frame();
  }
  check(`trains at full speed${bolted ? ', with the bolt,' : ''} can be dodged with ordinary reactions`, hit === 0 && trains > 15, `${trains} trains, ${hit} hits, ${fences} other things hit`);
}

// --- One place gives way to the next ---------------------------------------
if (part === 'places') {
  const c = await begun();
  const w = watcher(c);
  const from = Number(process.argv[3] ?? 0);
  toPlace(c, from); c.poke('distHi', 0); c.poke('distLo', 0x30);
  const seen = [], town = () => Array.from({ length: 18 }, (_, i) => c.peek('skyline', i)).join();
  const before = town();
  let look = from * 2, crowded = 0, spawned = 0, f = 0;
  for (; f < 4000 && !(c.peek('distHi') === 1 && c.peek('distLo') === 0x10); f++) {
    // The runner cannot be stopped: a crash is undone at once.
    if (c.peek('state') === 2) { c.poke('state', 1); c.poke('kind', 0); }
    c.press(...(f % 31 === 0 ? ['left'] : f % 47 === 0 ? ['right'] : [])); c.frame(); w.look();
    const things = [0, 1, 2, 3].filter((i) => c.peek('kind', i)).length;
    if (things) spawned++;
    if (c.peek('look') !== look) { look = c.peek('look'); seen.push(`${look} at ${c.peek('distHi')}${c.peek('distLo').toString(16).padStart(2, '0')}`); if (things && c.peek('distLo') === 0) crowded++; }
  }
  const next = (from + 1) % model.places.length;
  check(`from the ${model.places[from]}, night falls at 50 and the ${model.places[next]} comes at 100`, seen.join() === `${from * 2 + 1} at 050,${next * 2} at 100` && spawned > 50, seen.join());
  check('nothing is on the track when the place changes', crowded === 0);
  check('every frame of the change is 262 lines', w.ok(), JSON.stringify(w.seen));
  c.go(3, 'reset'); c.go(4);
  check('a new run starts where this one did, with its skyline', c.peek('look') === from * 2 && c.peek('place') === from && town().length > 0 && c.peek('nightAt') > 0);
  // The skyline, block by block, and what the fast thing sounds like as it comes.
  c.go(1); toPlace(c, from); for (const [n, v] of [['turned', 0], ['bendNow', 10], ['bendTo', 10], ['bendTime', 9]]) c.poke(n, v); c.go(4);
  const row = (r) => [0, 1, 2, 3, 4, 5].map((k) => { const v = c.peek('skyline', r * 6 + k), b = v.toString(2).padStart(8, '0'); return k % 3 === 1 ? b : [...b].reverse().join('').slice(k % 3 ? 0 : 4); }).join('').replace(/0/g, '.').replace(/1/g, 'X');
  check(`the skyline is the one of the ${model.places[from]}`, [0, 1, 2].map(row).join() === model.skylines[from].join(), row(2));
  c.put([TRAIN, c.peek('lane') ? 0 : 2, 40]); c.go(8);
  check('and its fast thing has its own sound', [3, 8, 7, 8, 4][from] === c.sound[0x16], String(c.sound[0x16]));
}

// --- A player who looks ahead ---------------------------------------------
if (part === 'player') {
  const c = await begun();
  toPlace(c, Number(process.argv[3] ?? 0) % model.places.length);
  // From 5 on, the player is in the third lap, where it is as fast as it gets.
  const later = Number(process.argv[3] ?? 0) > 4, lap3 = () => { if (later) { c.poke('level', 8); c.poke('speed', 2); c.poke('speedLo', 0xa0); } };
  lap3();
  let best = 0, runs = 0, frames = 0, coins = 0, deaths = {};
  const w = watcher(c);
  while (frames < FRAMES) {
    const buttons = [];
    if (c.peek('state') === 2) { runs++; const k = c.peek('kind') + ',' + c.peek('kind', 1); deaths[k] = (deaths[k] ?? 0) + 1; c.go(50); c.go(2, 'fire'); c.go(2); lap3(); frames += 54; }
    const lane = c.peek('lane'), step = c.peek('speed') + c.peek('speedLo') / 256;
    const things = [0, 1, 2, 3].map((i) => ({ kind: c.peek('kind', i), where: c.peek('where', i), far: c.peek('far', i) })).filter((t) => t.kind && t.far > 17);
    const mine = c.peek('fly') > 40 ? null : things.find((t) => t.where === lane && ![COIN, AIRCOIN, RAMP, BOLT].includes(t.kind) && t.far < 80);
    if (frames % 4 === 0) {
      if (mine?.kind === TRAIN || mine?.kind === SLOW) buttons.push(lane === 0 ? 'right' : lane === 2 ? 'left' : random(2) ? 'left' : 'right');
      else {
        const coin = things.find((t) => [COIN, RAMP, BOLT].includes(t.kind));
        if (coin && coin.where !== lane && coin === things[0]) buttons.push(coin.where > lane ? 'right' : 'left');
      }
    }
    if (mine?.kind === FENCE && mine.far < 17 + step * 9 && frames % 2 === 0) buttons.push('up');
    c.press(...buttons); c.frame(); frames++;
    w.look();
    const d = (c.peek('distHi') >> 4) * 1000 + (c.peek('distHi') & 15) * 100 + (c.peek('distLo') >> 4) * 10 + (c.peek('distLo') & 15);
    if (d > best) { best = d; coins = c.peek('coins').toString(16); }
  }
  check('every frame of a long game is 262 lines', w.ok(), JSON.stringify(w.seen));
  check(`a player who looks ahead gets a long way${later ? ' in the third lap' : ''}`, best >= 150, `furthest ${best} with ${coins} coins, ${runs} crashes, what was near ${JSON.stringify(deaths)}`);
}

// --- Any buttons at all ----------------------------------------------------
if (part === 'chance') {
  const c = await begun();
  toPlace(c, Number(process.argv[3] ?? 0) % model.places.length, 1);
  const w = watcher(c);
  const names = ['left', 'right', 'up', 'down', 'fire', 'select', 'mono'];
  for (let i = 0; i < FRAMES; i++) {
    if (i % 7 === 0) c.press(...names.filter(() => random(4) === 0), ...(random(300) === 0 ? ['reset'] : []));
    c.frame();
    w.look();
  }
  check('every frame of random play is 262 lines', w.ok(), JSON.stringify(w.seen));
}
process.exit(failed ? 1 : 0);
