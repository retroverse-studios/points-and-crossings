// Plays the cartridge on its web page, in a Chrome with no window: node tests/page.mjs [address] [folder for pictures]
// Uses the Chrome driver in ../trailerwright. With no address it serves site/ itself.
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
import { chrome } from '../../trailerwright/tools/chrome.mjs';
const site = fileURLToPath(new URL('../site/', import.meta.url)), [address, shots] = process.argv.slice(2);
const TYPES = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.svg': 'image/svg+xml', '.jpg': 'image/jpeg', '.png': 'image/png', '.mp4': 'video/mp4', '.vtt': 'text/vtt', '.woff2': 'font/woff2', '.pdf': 'application/pdf' };
const server = http.createServer((q, r) => { let f = path.join(site, decodeURIComponent(q.url.split('?')[0])); if (f.endsWith('/')) f += 'index.html'; fs.readFile(f, (e, b) => { r.writeHead(e ? 404 : 200, { 'content-type': TYPES[path.extname(f)] ?? 'application/octet-stream' }); r.end(b); }); });
await new Promise((r) => server.listen(0, '127.0.0.1', r));
const url = address?.startsWith('http') ? address : `http://127.0.0.1:${server.address().port}/`; let bad = 0;
const is = (ok, what) => { if (!ok) bad++; console.log(`${ok ? 'ok  ' : 'FAIL'} ${what}`); };
// The colours in a strip of the emulator's picture, from a picture of the page: how many dots are close to the one wanted?
const count = async (c, [x0, y0, x1, y1], [r, g, b], near = 70) => {
  const box = JSON.parse(await c.js(`(() => { const b = document.getElementById('screen').getBoundingClientRect(); return JSON.stringify({ x: b.x + scrollX, y: b.y + scrollY, width: b.width, height: b.height, scale: .5 }); })()`));
  const { data } = await c.send('Page.captureScreenshot', { format: 'png', clip: box });
  return c.js(`(async () => { const i = new Image(); i.src = 'data:image/png;base64,${data}'; await i.decode(); const k = document.createElement('canvas'); k.width = i.width; k.height = i.height; const t = k.getContext('2d'); t.drawImage(i, 0, 0); const w = i.width, h = i.height; const d = t.getImageData(w * ${x0}, h * ${y0}, w * ${x1 - x0}, h * ${y1 - y0}).data; let n = 0; for (let j = 0; j < d.length; j += 4) if (Math.hypot(d[j] - ${r}, d[j + 1] - ${g}, d[j + 2] - ${b}) < ${near}) n++; return 100 * n / (d.length / 4); })()`);
};
const until = async (c, strip, colour, test, ms) => { for (const end = Date.now() + ms; Date.now() < end; await c.wait(120)) if (test(await count(c, strip, colour))) return true; return false; };
const key = async (c, k, code, n, ms = 120) => { await c.send('Input.dispatchKeyEvent', { type: 'keyDown', key: k, code, windowsVirtualKeyCode: n }); await c.wait(ms); await c.send('Input.dispatchKeyEvent', { type: 'keyUp', key: k, code, windowsVirtualKeyCode: n }); await c.wait(ms); };
const TOP = [.05, .05, .95, .2], GROUND = [.05, .5, .3, .9], GREEN = [110, 156, 66], SAND = [184, 156, 64], BLUE = [104, 160, 224];

for (const [kind, size] of [['desktop', { width: 1440, height: 900 }], ['phone', { width: 390, height: 844, mobile: true }]]) {
  const c = await chrome(url, size);
  is(await c.js('document.documentElement.scrollWidth <= innerWidth'), `${kind}: no sideways scrolling`);
  await c.js(`document.querySelectorAll('img').forEach((i) => { i.loading = 'eager'; })`);
  is(await c.until(`[...document.images].every((i) => i.complete && i.naturalWidth)`, 15000), `${kind}: every picture loads`);
  is(await c.js(`document.fonts.load('20px "Barlow C"').then((f) => f.length > 0)`), `${kind}: the type loads`);
  is(await c.js(`[...document.querySelectorAll('.btn')].every((b) => b.getBoundingClientRect().height >= 44)`), `${kind}: buttons are big enough to tap`);
  if (shots) await c.shot(`${shots}/${kind}.png`, true);
  if (kind === 'desktop') {
    await c.js(`document.getElementById('screen').scrollIntoView({ block: 'center' }); document.getElementById('power').click()`);
    is(await c.until(`document.getElementById('cover').hidden`, 30000), 'the game starts');
    is(await until(c, GROUND, GREEN, (n) => n > 20, 8000), 'the title page shows the city');
    await key(c, 'ArrowRight', 'ArrowRight', 39);
    is(await until(c, GROUND, SAND, (n) => n > 20, 8000), 'right goes to the safari');
    await key(c, 'ArrowLeft', 'ArrowLeft', 37); await until(c, GROUND, GREEN, (n) => n > 20, 8000);
    await key(c, ' ', 'Space', 32);
    is(await until(c, TOP, BLUE, (n) => n > 20, 8000), 'the button starts a run, and the sky is there');
    if (shots) await c.shot(`${shots}/playing.png`);
    await c.js(`(() => { const b = document.getElementById('select'); b.dispatchEvent(new PointerEvent('pointerdown')); setTimeout(() => b.dispatchEvent(new PointerEvent('pointerup')), 60); })()`);
    is(await until(c, TOP, BLUE, (n) => n < 2, 8000), 'SELECT goes back to the title page');
  }
  is(!c.errors.length, `${kind}: no errors ${c.errors.join(' | ').slice(0, 300)}`); await c.close();
}
server.close(); console.log(bad ? `${bad} failed` : 'all ok'); process.exit(bad ? 1 : 0);
