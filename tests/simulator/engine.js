// JS port of MorphEngine.cpp (Morphing Clock v2). Kept frame-for-frame identical to the firmware:
// float maths is rounded to 32-bit with Math.fround, as on the ESP8266.
const Morph = (() => {
  const SH = 6, SW = 6, X0 = -1, W = 10, H = 15, BLANK = 10;
  const f = Math.fround;
  const lround = v => (v < 0 ? -Math.round(-v) : Math.round(v)) | 0;   // half away from zero, like lroundf
  const BITS = [0b11111100, 0b01100000, 0b11011010, 0b11110010, 0b01100110,
                0b10110110, 0b10111110, 0b11100000, 0b11111110, 0b11110110, 0];
  const STEPS = [SW + 1, SW + 2, SW + 1, SW + 1, SW, SW, SW + 1, SW + 2, SW + 1, SW + 2];

  class Bitmap {
    constructor() { this.row = new Uint16Array(H); }
    clear() { this.row.fill(0); }
    get(x, y) { const c = x - X0; return c >= 0 && c < W && y >= 0 && y < H ? (this.row[y] >> c) & 1 : 0; }
    set(x, y, on) {
      const c = x - X0;
      if (c < 0 || c >= W || y < 0 || y >= H) return;
      if (on) this.row[y] |= 1 << c; else this.row[y] &= ~(1 << c);
    }
    equals(o) { for (let y = 0; y < H; y++) if (this.row[y] !== o.row[y]) return false; return true; }
    hex() { let s = ''; for (let y = 0; y < H; y++) s += this.row[y].toString(16).padStart(3, '0'); return s; }
  }
  const line = (b, x, y, x2, y2, on) => {
    for (let i = Math.min(x, x2); i <= Math.max(x, x2); i++)
      for (let j = Math.min(y, y2); j <= Math.max(y, y2); j++) b.set(i, j, on);
  };
  function drawDigit(b, v) {
    b.clear();
    if (v > 10) return;
    const p = BITS[v];
    if (p & 0x80) line(b, 1, SH * 2 + 2, SW, SH * 2 + 2, 1);
    if (p & 0x40) line(b, SW + 1, SH * 2 + 1, SW + 1, SH + 2, 1);
    if (p & 0x20) line(b, SW + 1, 1, SW + 1, SH, 1);
    if (p & 0x10) line(b, 1, 0, SW, 0, 1);
    if (p & 0x08) line(b, 0, 1, 0, SH, 1);
    if (p & 0x04) line(b, 0, SH * 2 + 1, 0, SH + 2, 1);
    if (p & 0x02) line(b, 1, SH + 1, SW, SH + 1, 1);
  }
  const clean = Array.from({ length: 11 }, () => new Uint8Array(11));
  const easeInOut = t => t < 0.5 ? f(f(f(4 * t) * t) * t) : f(1 - f(f(Math.pow(f(f(-2 * t) + 2), 3)) / 2));

  class Cell {
    constructor() { this.b = new Bitmap(); this.from = 0; this.to = 0; this.mode = 0; this.i = 0; this.n = 0; this.pairs = []; this.dirty = true; drawDigit(this.b, 0); }
    snap(v) { drawDigit(this.b, v); this.from = this.to = v; this.mode = 0; this.dirty = true; }
    animating() { return this.mode !== 0; }
    value() { return this.to; }
    setTarget(v, style, flowFrames) {
      if (this.mode) this.snap(this.to);
      if (v === this.to) return;
      this.from = this.to; this.to = v; this.i = 0;
      if (style === 0 && clean[this.from][this.to]) { this.mode = 1; this.n = STEPS[this.to]; }
      else this.startFlow(flowFrames < 2 ? 2 : flowFrames);
    }
    step() {
      if (!this.mode) return false;
      if (this.mode === 1) this.classicStep(this.i); else this.flowFrame(this.i + 1);
      this.i++;
      if (this.i >= this.n) this.mode = 0;
      this.dirty = true;
      return true;
    }
    classicStep(i) {
      const b = this.b, dp = (x, y, on) => b.set(x, y, on), dl = (x, y, x2, y2, on) => line(b, x, y, x2, y2, on);
      const c = 1, K = 0, v = this.from;
      switch (this.to) {
        case 2:
          if (i < SW) { dp(SW - i, SH * 2 + 2, c); dp(SW - i, SH + 1, c); dp(SW - i, 0, c); }
          dl(SW + 1 - i, 1, SW + 1 - i, SH, K); dl(SW - i, 1, SW - i, SH, c); break;
        case 3: dl(i, 1, i, SH, K); dl(1 + i, 1, 1 + i, SH, c); break;
        case 4: dp(SW - i, SH * 2 + 2, K); dp(0, SH * 2 + 1 - i, c); dp(1 + i, 0, K); break;
        case 5: dp(SW + 1, SH + 2 + i, K); dp(SW - i, SH * 2 + 2, c); dp(SW - i, 0, c); break;
        case 6: dl(SW - i, 1, SW - i, SH, c); if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K); break;
        case 7:
          dl(i - 1, 1, i - 1, SH, K); dl(i, 1, i, SH, c);
          dl(i - 1, SH * 2 + 1, i - 1, SH + 2, K); dl(i, SH * 2 + 1, i, SH + 2, c);
          dp(1 + i, 0, K); dp(1 + i, SH + 1, K); break;
        case 8:
          dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c);
          if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
          dl(SW - i, 1, SW - i, SH, c);
          if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
          if (i < SW) { dp(SW - i, 0, c); dp(SW - i, SH + 1, c); } break;
        case 9: dl(i - 1, 1, i - 1, SH, K); dl(i, 1, i, SH, c); break;
        case 0:
          if (v === 1) {
            dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c); if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
            dl(SW - i, 1, SW - i, SH, c); if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
            if (i < SW) dp(SW - i, SH * 2 + 2, c); if (i < SW) dp(SW - i, 0, c);
          }
          if (v === 2) {
            dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c); if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
            dp(1 + i, SH + 1, K); if (i < SW) dp(SW + 1, SH - i, c);
          }
          if (v === 3) {
            dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c); if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
            dl(SW - i, 1, SW - i, SH, c); if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
            dp(SW - i, SH + 1, K);
          }
          if (v === 5 && i < SW) { if (i > 0) dl(1 + i, SH * 2 + 1, 1 + i, SH + 2, K); dl(2 + i, SH * 2 + 1, 2 + i, SH + 2, c); }
          if (v === 5 || v === 9) { if (i < SW) dp(SW - i, SH + 1, K); if (i < SW) dp(0, SH - i, c); }
          break;
        case 1:
          dl(i - 1, 1, i - 1, SH, K); dl(i, 1, i, SH, c);
          dl(i - 1, SH * 2 + 1, i - 1, SH + 2, K); dl(i, SH * 2 + 1, i, SH + 2, c);
          dp(1 + i, SH * 2 + 2, K); dp(1 + i, 0, K); dp(1 + i, SH + 1, K); break;
      }
    }
    startFlow(frames) {
      this.mode = 2; this.n = frames; const P = this.pairs = [];
      const S = [], T = [], tb = new Bitmap(); drawDigit(tb, this.to);
      for (let y = 0; y < H; y++) for (let x = X0; x < X0 + W; x++) {
        if (this.b.get(x, y) && S.length < 64) S.push([x, y]);
        if (tb.get(x, y) && T.length < 64) T.push([x, y]);
      }
      const cx = (SW / 2 | 0) + 1, cy = SH + 1, MAX = 96;
      if (!T.length) { for (const s of S) if (P.length < MAX) P.push([s[0], s[1], cx, cy]); return; }
      if (!S.length) { for (const t of T) if (P.length < MAX) P.push([cx, cy, t[0], t[1]]); return; }
      const used = new Uint8Array(S.length), done = new Uint8Array(T.length);
      const d2 = (a, b) => (a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2;
      for (let t = 0; t < T.length; t++)
        for (let s = 0; s < S.length; s++)
          if (!used[s] && S[s][0] === T[t][0] && S[s][1] === T[t][1]) { used[s] = done[t] = 1; P.push([S[s][0], S[s][1], T[t][0], T[t][1]]); break; }
      for (let t = 0; t < T.length && P.length < MAX; t++) {
        if (done[t]) continue;
        let best = -1, bd = 1 << 30;
        for (let pass = 0; pass < 2 && best < 0; pass++)
          for (let s = 0; s < S.length; s++) { if (pass === 0 && used[s]) continue; const d = d2(S[s], T[t]); if (d < bd) { bd = d; best = s; } }
        used[best] = 1; P.push([S[best][0], S[best][1], T[t][0], T[t][1]]);
      }
      for (let s = 0; s < S.length && P.length < MAX; s++) {
        if (used[s]) continue;
        let best = 0, bd = 1 << 30;
        for (let t = 0; t < T.length; t++) { const d = d2(S[s], T[t]); if (d < bd) { bd = d; best = t; } }
        P.push([S[s][0], S[s][1], T[best][0], T[best][1]]);
      }
    }
    flowFrame(k) {
      if (k >= this.n) { drawDigit(this.b, this.to); return; }
      const e = easeInOut(f(k / this.n));
      this.b.clear();
      for (const [sx, sy, tx, ty] of this.pairs)
        this.b.set(lround(f(sx + f((tx - sx) * e))), lround(f(sy + f((ty - sy) * e))), 1);
    }
  }

  function initTables() {
    const want = new Bitmap();
    for (let a = 0; a < 10; a++) for (let t = 0; t < 10; t++) {
      if (a === t) continue;
      const r = new Cell(); r.snap(a); clean[a][t] = 1; r.setTarget(t, 0, 2);
      while (r.animating()) r.step();
      drawDigit(want, t); clean[a][t] = r.b.equals(want) ? 1 : 0;
    }
  }
  initTables();
  return { SH, SW, X0, W, H, BLANK, Bitmap, Cell, drawDigit, clean };
})();
if (typeof module !== 'undefined') module.exports = Morph;
