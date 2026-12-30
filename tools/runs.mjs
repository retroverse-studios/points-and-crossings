// Runs played by a program, on the cartridge itself, for the report page to show.
//   node tools/runs.mjs 0 4       plays runs 0 to 3 and writes them to build/runs-0.json
// The program sees what is on the screen, some frames late, and sometimes does the wrong thing: how late and
// how often is the player's `late` and `slips`, and it tires as it goes on. What each run did is written down here as it happens, and
// beside it the link the cartridge made of it, so the page can be tested against both.
import fs from 'node:fs';
import { start, readSymbols } from '../tests/console.mjs';

const root = decodeURI(new URL('..', import.meta.url).pathname);
readSymbols(root + 'build/points.sym');
const COIN = 1, FENCE = 2, TRAIN = 3, SLOW = 4, RAMP = 5, AIR = 6, BOLT = 7, STAT = 0xf066 + 128, MOST = 5 * 3600;
const LETTERS = '0123456789ABCDEFGHIJKLMNOPQRSTUV';
export const PLAYERS = [
  { name: 'new to it', late: 26, slips: 34 }, { name: 'steady', late: 20, slips: 12 }, { name: 'quick', late: 14, slips: 5 },
  { name: 'careful, and leaves the coins', late: 18, slips: 8, shy: true }, { name: 'after every coin', late: 20, slips: 10, greedy: true },
];

async function run(n) {
  const p = PLAYERS[n % PLAYERS.length], c = await start(root + 'build/points.bin', 12);
  let seed = 7919 * n + 4321;
  const random = (k) => (seed = (seed * 1103515245 + 12345) & 0x7fffffff, Math.floor(seed / 65536) % k);
  const go = (k, ...b) => { c.press(...b); for (let i = 0; i < k; i++) c.frame(); };
  go(20 + random(400));
  const from = n % 3 ? 0 : random(10); // most people begin where the game does
  go(2, 'down'); go(2);
  for (let i = 0; i < from >> 1; i++) { go(2, 'right'); go(2); }
  go(2, 'down'); go(2); if (from & 1) { go(2, 'right'); go(2); }
  const chosen = c.peek('chosen');
  go(3, 'fire'); go(3);
  c.poke('rnd', 1 + random(255)); c.poke('rnd2', random(256));      // other dice for each
  const far = () => { const h = c.peek('distHi'), l = c.peek('distLo'); return (h >> 4) * 1000 + (h & 15) * 100 + (l >> 4) * 10 + (l & 15); };
  const list = () => [0, 1, 2, 3].map((i) => ({ kind: c.peek('kind', i), where: c.peek('where', i), far: c.peek('far', i) }));
  const past = [], did = { crashes: [], looks: [], ramps: 0, bolts: 0, jumps: 0 };
  let frames = 0, before = { state: 1, fly: 0, bolt: 0, jump: 0 }, press = 0, held = [];
  while (frames < MOST) {
    past.push({ things: list(), flash: c.peek('pending') ? c.peek('runLane') : -1 });
    const see = past.length > p.late ? past.shift() : null, lane = c.peek('lane');
    let want = [];
    if (see && press <= 0 && c.peek('state') === 1) {
      const step = c.peek('rate') + c.peek('rateLo') / 256, near = 16 + step * (p.late + 14);
      const bad = (l) => see.flash === l || see.things.some((t) => t.where === l && [FENCE, TRAIN, SLOW].includes(t.kind) && t.far > 12 && t.far < near + (t.kind === TRAIN ? 60 : 30));
      const ahead = see.things.filter((t) => t.where === lane && t.kind && t.far > 12).sort((a, b) => a.far - b.far)[0];
      // How far off it is now, and not when it was seen.
      const low = ahead?.kind === FENCE && ahead.far - step * p.late < 16 + step * 15 && ahead.far - step * p.late > 16;
      const others = [lane - 1, lane + 1].filter((l) => l >= 0 && l <= 2);
      if (low) want = ['fire'];
      else if (bad(lane) && !(ahead?.kind === FENCE && see.flash !== lane && random(3))) { const to = others.filter((l) => !bad(l)); if (to.length) want = [to[random(to.length)] < lane ? 'left' : 'right']; }
      else if (!p.shy) {
        const good = see.things.filter((t) => [COIN, RAMP, BOLT].includes(t.kind) && t.far > near * .6 && t.far < near * 2.2).sort((a, b) => (b.kind === BOLT) - (a.kind === BOLT) || a.far - b.far)[0];
        if (good && Math.abs(good.where - lane) === 1 && !bad(good.where) && (p.greedy || random(8) === 0)) want = [good.where < lane ? 'left' : 'right'];
      }
      if (want.length) { press = 10; if (random(100) < p.slips + frames / 180) want = random(2) ? [] : [['left', 'right', 'fire'][random(3)]]; }
      held = want;
    }
    if (press < 8) held = [];
    press--;
    const kinds = list();
    c.press(...held); c.frame(); frames++;
    const now = { state: c.peek('state'), fly: c.peek('fly'), bolt: c.peek('bolt'), jump: c.peek('jump') }, d = far(), look = c.peek('place') * 2 + c.peek('night');
    if (did.looks.at(-1)?.[1] !== look) did.looks.push([d, look]);
    if (now.fly && !before.fly) did.ramps++;
    if (now.bolt > before.bolt) did.bolts++;
    if (now.jump > before.jump) did.jumps++;
    if (now.state === 2 && before.state === 1) {
      // The nearest thing, on whichever track: a runner on the way over can still be hit on the one they left.
      const t = kinds.filter((k) => [FENCE, TRAIN, SLOW].includes(k.kind) && k.far < 30).sort((a, b) => Math.abs(a.far - 16) - Math.abs(b.far - 16))[0];
      did.crashes.push([d, { [FENCE]: 1, [TRAIN]: 2, [SLOW]: 3 }[t?.kind] ?? 0]); past.length = 0;
      if (!c.peek('again')) break;
    }
    before = now;
  }
  if (c.peek('state') !== 2) return null;                           // still running after five minutes
  while (c.peek('wait')) go(1);
  const places = Array.from({ length: 10 }, (_, i) => c.peek(STAT + i)), end = far();
  go(3, 'down'); go(3); go(3, 'down'); go(12);
  c.save(root + `build/runs/${n}.png`);
  // The letters, from the memory the code was made from: tests/play.mjs shows that a reader finds the same in the picture.
  const FIELDS = [...Array(10).fill(6), 8, 8, 8, 4, 4, 3, 8, 6, 5, 6, 5, 6, 5, 6, 5, 6, 6, 8, 8];
  const kept = [...Array.from({ length: 26 }, (_, i) => c.peek('rSave', i)), 1 << 4 | chosen, c.peek('distHi'), c.peek('distLo')];
  const v = kept.map((x, i) => x.toString(2).padStart(FIELDS[i], '0')).join('').match(/.{5}/g).map((t) => parseInt(t, 2));
  return { n, player: p.name, link: 'T' + [...v, v.reduce((a, x) => (5 * a + x) & 31, 0)].map((x) => LETTERS[x]).join(''), chosen, far: end, seconds: Math.round(frames / 60), places, ...did };
}

const [first = 0, many = 10] = process.argv.slice(2).map(Number), out = [];
fs.mkdirSync(root + 'build/runs', { recursive: true });
for (let n = first; n < first + many; n++) {
  const r = await run(n);
  if (r) { out.push(r); console.log(`${n} ${r.player}: from ${r.chosen}, ${r.far} in ${r.seconds} s, ${r.places.join(' ')}, ramps ${r.ramps}, bolts ${r.bolts}, jumps ${r.jumps}, crashes ${r.crashes.map((x) => x.join(':')).join(' ')}`); } else console.log(`${n} still running`);
  fs.writeFileSync(root + `build/runs-${first}.json`, JSON.stringify(out));
}
