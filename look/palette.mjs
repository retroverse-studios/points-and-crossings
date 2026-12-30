import { createRequire } from 'node:module'; import fs from 'node:fs';
const require=createRequire(import.meta.url);
const m=require('6502.ts/lib/machine/stella/tia/palette');
const a=m.NTSC||m.default?.NTSC; fs.writeFileSync('build/palette.json',JSON.stringify(Array.from(a).map(v=>[v&255,(v>>8)&255,(v>>16)&255]))); console.log(a.length);
