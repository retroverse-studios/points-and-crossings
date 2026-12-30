// Plays the cartridge and checks it. Run `make -j8 test` to run the parts
// side by side, or `node tests/play.mjs meet` for one of them. The long parts
// take a number, which decides how the dice fall. For `rails` it is which of
// the three ways of drawing to look at, and for `things` and
// `colours` it is the era.
import fs from 'node:fs';
import { start, readSymbols } from './console.mjs';

readSymbols('build/points.sym');
const model = JSON.parse(fs.readFileSync('build/gen/model.json', 'utf8'));
const COIN = 1, FENCE = 2, TRAIN = 3;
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
      const far = [0, 1, 2, 3].filter((i) => c.peek('kind', i)).map((i) => c.peek('far', i));
      if (far[0] < 20 && far[1] < 20) seen['two at once'] = (seen['two at once'] ?? 0) + 1;
      if (far.some((f, i) => i && f <= far[i - 1])) seen['out of order'] = (seen['out of order'] ?? 0) + 1;
      seen[c.lines] = (seen[c.lines] ?? 0) + 1;
      if (c.lines === 262 || told.has(c.lines) || told.size > 3) return;
      told.add(c.lines);
      const four = (n) => [0, 1, 2, 3].map((i) => c.peek(n, i)).join();
      console.log(`    odd frame, ${c.lines} lines:`, names.map((n) => n + ' ' + four(n)).join('; '),
        ['state', 'event', 'bendNow', 'runX', 'jump', 'speed', 'speedLo', 'night', 'nightAt', 'distHi', 'distLo', 'coins', 'turned', 'runLeft', 'pending', 'delay', 'top', 'end'].map((n) => n + ' ' + c.peek(n)).join(', '));
    },
    ok: () => Object.keys(seen).length === 1 && seen[262] > 0,
  };
}

// Puts the game in an era, by day.
const toEra = (c, n) => { c.poke('era', n); c.poke('look', n * 2); c.poke('lookOld', n * 2); c.poke('distHi', n * 2); c.poke('night', 0); c.poke('nightAt', 0); c.poke('townNew', 1); };

async function begun() {
  const c = await start('build/points.bin', 12);
  c.go = (n, ...b) => { c.press(...b); for (let i = 0; i < n; i++) c.frame(); };
  // The dice are rolled on every frame, so the wait decides the game.
  c.go(20 + 13 * Number(process.argv[3] ?? 0)); c.go(3, 'fire'); c.go(3);
  c.put = (...things) => {
    for (let i = 0; i < 4; i++) {
      const [k, w, f] = things[i] ?? [0, 0, 0];
      c.poke('kind', k, i); c.poke('where', w, i); c.poke('far', f, i);
    }
    c.poke('pending', 0);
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
}

// --- The rails, on every line, in every bend ------------------------------
if (part === 'rails') {
  const c = await begun();
  c.go(60);
  let wrong = 0, looked = 0;
  // Find the horizon: the picture is 192 lines and the track is the last 130.
  const top = (() => { for (let y = 0; y < c.height; y++) if ((c.pixels[y * c.width + 12] & 0xffffff) !== 0) return y; })() - 1;
  for (let bend = 0; bend <= 20; bend++) {
    c.put(); c.poke('rails', Number(process.argv[3] ?? 3)); c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 20); c.poke('nightAt', 0);
    c.go(3);
    const start = top + 47 + 2;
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

// --- Coins, barriers and trains stand on their tracks ----------------------
if (part === 'things') {
  const c = await begun();
  const era = Number(process.argv[3] ?? 0);
  toEra(c, era); c.go(70);
  let wrong = 0, looked = 0, worst = 0;
  const top = (() => { for (let y = 0; y < c.height; y++) if ((c.pixels[y * c.width + 12] & 0xffffff) !== 0) return y; })() - 1;
  for (const bend of [0, 5, 10, 15, 20]) for (const kind of [COIN, FENCE, TRAIN]) for (const where of [0, 1, 2]) for (const far of [30, 45, 70, 100, 140]) {
    c.poke('state', 2); c.poke('wait', 200);            // after a crash nothing moves
    c.poke('runX', where === 0 ? 111 : 41); c.poke('lane', where === 0 ? 2 : 0);
    c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 20);
    c.put([kind, where, far]);
    c.go(4);
    const row = model.rowOf[c.peek('far')], high = model.high[kind - 1][model.sizeOf[row]];
    const x = model.centre + model.bend[bend][row] + (where - 1) * model.spread[row];
    // Look across it near the top, where all of them are solid, and find the
    // middle of what is there.
    const line = top + 51 + (64 - row) * 2 - Math.floor(high * 1.6);
    const at = (n) => c.pixels[line * c.width + n], ground = at(12);
    let a = x, b = x;
    while (a > 8 && (at(a - 1) !== ground || at(a - 2) !== ground)) a--;
    while (b < 158 && (at(b + 1) !== ground || at(b + 2) !== ground)) b++;
    const off = Math.abs((a + b + 1) / 2 - x);
    looked++; worst = Math.max(worst, at(x) === ground && at(x - 1) === ground ? 99 : off);
    if (off > 3 || (at(x) === ground && at(x - 1) === ground)) { wrong++; if (wrong < 8) console.log('    kind', kind, 'track', where, 'far', far, 'bend', bend - 10, 'from', a, 'to', b, 'not round', x); }
  }
  check(`things stand on their tracks: ${model.eras[era]}`, wrong === 0, `${looked} looked at, ${wrong} wrong, worst ${worst} dots out`);
}

// --- No stray colours beside a train ---------------------------------------
if (part === 'colours') {
  const c = await begun();
  const era = Number(process.argv[3] ?? 0);
  toEra(c, era); c.go(70);
  const top = (() => { for (let y = 0; y < c.height; y++) if ((c.pixels[y * c.width + 12] & 0xffffff) !== 0) return y; })() - 1;
  let wrong = 0, looked = 0;
  for (const bend of [0, 5, 10, 15, 20]) for (const where of [0, 1, 2]) for (const far of [40, 60, 90, 130]) {
    // The runner is on the train's track, behind it, and out of the way.
    c.poke('state', 2); c.poke('wait', 200); c.poke('rails', where + 1); c.poke('runX', [41, 76, 111][where]); c.poke('lane', where);
    c.poke('bendNow', bend); c.poke('bendTo', bend); c.poke('bendTime', 20);
    c.put([TRAIN, where, far]); c.go(4);
    const line = (row) => top + 51 + (64 - row) * 2;
    const feet = model.rowOf[far], high = model.high[TRAIN - 1][model.sizeOf[feet]];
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
  check(`the other two rails keep their colour beside a train: ${model.eras[era]}`, wrong === 0 && looked > 300, `${looked} places, ${wrong} wrong`);
}

// --- Somebody with ordinary reactions --------------------------------------
// They act on what was on the screen 24 frames ago, which is 0.4 seconds, and
// they do not know a train is there until its rail flashes.
if (part === 'slow') {
  const c = await begun();
  const past = [];
  let hit = 0, trains = 0, before = 0, fences = 0, soonest = 999;
  for (let f = 0; f < FRAMES; f++) {
    // Always at full speed, which is the hardest it gets.
    c.poke('speed', 2); c.poke('speedLo', 0xc0);
    if (c.peek('state') === 2) { if (c.peek('kind') === TRAIN) hit++; else fences++; c.poke('state', 1); c.put(); c.poke('gap', 30); past.length = 0; }
    const kinds = [0, 1, 2, 3].map((i) => ({ kind: c.peek('kind', i), where: c.peek('where', i), far: c.peek('far', i) }));
    const train = kinds.find((t) => t.kind === TRAIN);
    const flashing = train ? train.where : c.peek('pending') ? c.peek('runLane') : -1;
    if (train && !before) trains++;
    before = train ? 1 : 0;
    past.push({ flashing, fence: kinds.find((t) => t.kind === FENCE && t.far > 17) });
    const then = past.length > 24 ? past.shift() : null;
    const buttons = [], lane = c.peek('lane');
    if (then && f % 12 < 2) {
      if (then.flashing === lane) buttons.push(lane === 0 ? 'right' : lane === 2 ? 'left' : random(2) ? 'left' : 'right');
      else if (then.fence?.where === lane) { const to = lane === 1 ? (then.flashing === 0 ? 2 : 0) : 1; if (to !== then.flashing) buttons.push(to > lane ? 'right' : 'left'); }
    }
    c.press(...buttons); c.frame();
  }
  check('trains at full speed can be dodged with ordinary reactions', hit === 0 && trains > 15, `${trains} trains, ${hit} hits, ${fences} barriers hit`);
}

// --- One era gives way to the next -----------------------------------------
if (part === 'eras') {
  const c = await begun();
  const w = watcher(c);
  const seen = [];
  // Along a clear track, but with things put on it by the game as usual. The
  // runner cannot be stopped: a crash is undone at once.
  c.poke('distHi', 1); c.poke('distLo', 0x80); c.poke('era', 0); c.poke('look', 1); c.poke('lookOld', 1); c.poke('night', 1);
  let before = c.peek('era'), crowded = 0, spawned = 0;
  const town = () => Array.from({ length: 18 }, (_, i) => c.peek('skyline', i)).join();
  for (let f = 0; f < 1100; f++) {
    if (c.peek('state') === 2) { c.poke('state', 1); c.poke('kind', 0); }
    c.press(...(f % 31 === 0 ? ['left'] : f % 47 === 0 ? ['right'] : [])); c.frame(); w.look();
    const things = [0, 1, 2, 3].filter((i) => c.peek('kind', i)).length, era = c.peek('era');
    if (things && f < 250) spawned++;
    if (era !== before) { seen.push(era); if (things) crowded++; before = era; }
  }
  check('at 200 the horses give way to today', seen.join() === '1' && spawned > 0, `eras seen ${seen.join()}, now at ${c.peek('distHi')},${c.peek('distLo').toString(16)}`);
  check('nothing is on the track when they do', crowded === 0);
  check('every frame of the change is 262 lines', w.ok(), JSON.stringify(w.seen));
  const today = town();
  c.go(3, 'reset'); c.go(4);
  check('a new run starts with the horses, and their skyline', c.peek('era') === 0 && c.peek('look') === 0 && town() !== today);
}

// --- A player who looks ahead ---------------------------------------------
if (part === 'player') {
  const c = await begun();
  let best = 0, runs = 0, frames = 0, coins = 0, deaths = {};
  const w = watcher(c);
  while (frames < FRAMES) {
    const buttons = [];
    if (c.peek('state') === 2) { runs++; const k = c.peek('kind') + ',' + c.peek('kind', 1); deaths[k] = (deaths[k] ?? 0) + 1; c.go(50); c.go(2, 'fire'); c.go(2); frames += 54; }
    const lane = c.peek('lane'), step = c.peek('speed') + c.peek('speedLo') / 256;
    const things = [0, 1, 2, 3].map((i) => ({ kind: c.peek('kind', i), where: c.peek('where', i), far: c.peek('far', i) })).filter((t) => t.kind && t.far > 17);
    const mine = things.find((t) => t.where === lane && t.kind !== COIN && t.far < 80);
    if (frames % 4 === 0) {
      if (mine?.kind === TRAIN) buttons.push(lane === 0 ? 'right' : lane === 2 ? 'left' : random(2) ? 'left' : 'right');
      else {
        const coin = things.find((t) => t.kind === COIN);
        if (coin && coin.where !== lane && coin === things[0]) buttons.push(coin.where > lane ? 'right' : 'left');
      }
    }
    if (mine?.kind === FENCE && mine.far < 17 + step * 9 && frames % 2 === 0) buttons.push('up');
    c.press(...buttons); c.frame(); frames++;
    w.look();
    const d = (c.peek('distHi') & 15) * 100 + (c.peek('distLo') >> 4) * 10 + (c.peek('distLo') & 15);
    if (d > best) { best = d; coins = c.peek('coins').toString(16); }
  }
  check('every frame of a long game is 262 lines', w.ok(), JSON.stringify(w.seen));
  check('a player who looks ahead gets a long way', best >= 150, `furthest ${best} with ${coins} coins, ${runs} crashes, what was near ${JSON.stringify(deaths)}`);
}

// --- Any buttons at all ----------------------------------------------------
if (part === 'chance') {
  const c = await begun();
  const w = watcher(c);
  const names = ['left', 'right', 'up', 'down', 'fire'];
  for (let i = 0; i < FRAMES; i++) {
    if (i % 7 === 0) c.press(...names.filter(() => random(4) === 0), ...(random(300) === 0 ? ['reset'] : []));
    c.frame();
    w.look();
  }
  check('every frame of random play is 262 lines', w.ok(), JSON.stringify(w.seen));
}
process.exit(failed ? 1 : 0);
