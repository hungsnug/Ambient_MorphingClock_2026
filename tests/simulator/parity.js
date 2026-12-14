const M = require('./engine.js');
const ref = require('./cpp_frames.json');
let ok = 0, bad = 0, frames = 0;
for (const [key, want] of Object.entries(ref)) {
  const [st, rest] = key.split(':'); const [a, b] = rest.split('>').map(Number);
  const c = new M.Cell(); c.snap(a); c.setTarget(b, Number(st), 10);
  const got = []; while (c.animating()) { c.step(); got.push(c.b.hex()); }
  frames += want.length;
  if (JSON.stringify(got) === JSON.stringify(want)) ok++; else { bad++; if (bad < 5) console.log('mismatch', key, got.length, want.length); }
}
console.log(`JS vs C++ engine: ${ok} transitions identical, ${bad} different, ${frames} frames compared`);
process.exit(bad ? 1 : 0);
