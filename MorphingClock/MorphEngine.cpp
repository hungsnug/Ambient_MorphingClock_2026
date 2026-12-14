#include "MorphEngine.h"
#include <string.h>
#include <math.h>

namespace morph {

// ---------- Bitmap ----------
void Bitmap::clear() { memset(row, 0, sizeof(row)); }
bool Bitmap::get(int x, int y) const {
  int c = x - CELL_X0;
  if (c < 0 || c >= CELL_W || y < 0 || y >= CELL_H) return false;
  return (row[y] >> c) & 1;
}
void Bitmap::set(int x, int y, bool on) {
  int c = x - CELL_X0;
  if (c < 0 || c >= CELL_W || y < 0 || y >= CELL_H) return;
  if (on) row[y] |= (1u << c); else row[y] &= ~(1u << c);
}
bool Bitmap::equals(const Bitmap& o) const { return memcmp(row, o.row, sizeof(row)) == 0; }
int Bitmap::count() const {
  int n = 0;
  for (int y = 0; y < CELL_H; y++) for (uint16_t r = row[y]; r; r &= r - 1) n++;
  return n;
}

// ---------- Static digits (Hari's segment layout) ----------
static const uint8_t BITS[11] = {
  0b11111100, 0b01100000, 0b11011010, 0b11110010, 0b01100110,
  0b10110110, 0b10111110, 0b11100000, 0b11111110, 0b11110110, 0b00000000 };

static void line(Bitmap& b, int x, int y, int x2, int y2, bool on) {
  int xa = x < x2 ? x : x2, xb = x < x2 ? x2 : x, ya = y < y2 ? y : y2, yb = y < y2 ? y2 : y;
  for (int i = xa; i <= xb; i++) for (int j = ya; j <= yb; j++) b.set(i, j, on);  // all lines are axis-aligned
}

void drawDigit(Bitmap& b, uint8_t v) {
  b.clear();
  if (v > 10) return;
  uint8_t p = BITS[v];
  if (p & 0x80) line(b, 1, SH * 2 + 2, SW, SH * 2 + 2, true);        // A
  if (p & 0x40) line(b, SW + 1, SH * 2 + 1, SW + 1, SH + 2, true);   // B
  if (p & 0x20) line(b, SW + 1, 1, SW + 1, SH, true);                // C
  if (p & 0x10) line(b, 1, 0, SW, 0, true);                          // D
  if (p & 0x08) line(b, 0, 1, 0, SH, true);                          // E
  if (p & 0x04) line(b, 0, SH * 2 + 1, 0, SH + 2, true);             // F
  if (p & 0x02) line(b, 1, SH + 1, SW, SH + 1, true);                // G
}

static const uint8_t STEPS[10] = { SW + 1, SW + 2, SW + 1, SW + 1, SW, SW, SW + 1, SW + 2, SW + 1, SW + 2 };
int classicSteps(uint8_t to) { return to < 10 ? STEPS[to] : 0; }

static uint8_t cleanTable[11][11];
bool classicIsClean(uint8_t from, uint8_t to) { return from < 11 && to < 11 && cleanTable[from][to]; }

void initTables() {
  // Replay every classic morph once and keep only the ones that end exactly on the target digit.
  // Entries are marked clean temporarily so setTarget() picks the classic path, then verified.
  memset(cleanTable, 0, sizeof(cleanTable));
  Bitmap want;
  for (uint8_t a = 0; a < 10; a++)
    for (uint8_t t = 0; t < 10; t++) {
      if (a == t) continue;
      Cell r;
      r.snap(a);
      cleanTable[a][t] = 1;
      r.setTarget(t, STYLE_CLASSIC, 2);
      while (r.animating()) r.step();
      drawDigit(want, t);
      cleanTable[a][t] = r.bitmap().equals(want) ? 1 : 0;
    }
}

// ---------- Cell ----------
Cell::Cell() : dirty(true), _from(0), _to(0), _mode(0), _i(0), _n(0), _np(0) { drawDigit(_b, 0); }

void Cell::snap(uint8_t v) {
  drawDigit(_b, v);
  _from = _to = v;
  _mode = 0;
  dirty = true;
}

void Cell::setTarget(uint8_t v, Style style, uint8_t flowFrames) {
  if (_mode != 0) snap(_to);           // finish the running morph instantly
  if (v == _to) return;
  _from = _to;
  _to = v;
  _i = 0;
  if (style == STYLE_CLASSIC && classicIsClean(_from, _to)) {
    _mode = 1;
    _n = classicSteps(_to);
  } else {
    startFlow(flowFrames < 2 ? 2 : flowFrames);
  }
}

bool Cell::step() {
  if (_mode == 0) return false;
  if (_mode == 1) classicStep(_i);
  else flowFrame(_i + 1);
  _i++;
  if (_i >= _n) _mode = 0;
  dirty = true;
  return true;
}

void Cell::dl(int x, int y, int x2, int y2, bool on) { line(_b, x, y, x2, y2, on); }

// One iteration of Hari's MorphN() loop body (each iteration was followed by delay(animSpeed)).
// Ported from Digit.cpp, including the fix to the 2->0 morph.
void Cell::classicStep(int i) {
  const bool c = true, K = false;
  const uint8_t v = _from;
  switch (_to) {
    case 2:
      if (i < SW) { dp(SW - i, SH * 2 + 2, c); dp(SW - i, SH + 1, c); dp(SW - i, 0, c); }
      dl(SW + 1 - i, 1, SW + 1 - i, SH, K);
      dl(SW - i, 1, SW - i, SH, c);
      break;
    case 3:
      dl(i, 1, i, SH, K); dl(1 + i, 1, 1 + i, SH, c);
      break;
    case 4:
      dp(SW - i, SH * 2 + 2, K); dp(0, SH * 2 + 1 - i, c); dp(1 + i, 0, K);
      break;
    case 5:
      dp(SW + 1, SH + 2 + i, K); dp(SW - i, SH * 2 + 2, c); dp(SW - i, 0, c);
      break;
    case 6:
      dl(SW - i, 1, SW - i, SH, c);
      if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
      break;
    case 7:
      dl(i - 1, 1, i - 1, SH, K); dl(i, 1, i, SH, c);
      dl(i - 1, SH * 2 + 1, i - 1, SH + 2, K); dl(i, SH * 2 + 1, i, SH + 2, c);
      dp(1 + i, 0, K); dp(1 + i, SH + 1, K);
      break;
    case 8:
      dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c);
      if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
      dl(SW - i, 1, SW - i, SH, c);
      if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
      if (i < SW) { dp(SW - i, 0, c); dp(SW - i, SH + 1, c); }
      break;
    case 9:
      dl(i - 1, 1, i - 1, SH, K); dl(i, 1, i, SH, c);
      break;
    case 0:
      if (v == 1) {
        dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c);
        if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
        dl(SW - i, 1, SW - i, SH, c);
        if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
        if (i < SW) dp(SW - i, SH * 2 + 2, c);
        if (i < SW) dp(SW - i, 0, c);
      }
      if (v == 2) {
        dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c);
        if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
        dp(1 + i, SH + 1, K);
        if (i < SW) dp(SW + 1, SH - i, c);  // fixed: original started at SH + 1
      }
      if (v == 3) {
        dl(SW - i, SH * 2 + 1, SW - i, SH + 2, c);
        if (i > 0) dl(SW - i + 1, SH * 2 + 1, SW - i + 1, SH + 2, K);
        dl(SW - i, 1, SW - i, SH, c);
        if (i > 0) dl(SW - i + 1, 1, SW - i + 1, SH, K);
        dp(SW - i, SH + 1, K);
      }
      if (v == 5) {
        if (i < SW) {
          if (i > 0) dl(1 + i, SH * 2 + 1, 1 + i, SH + 2, K);
          dl(2 + i, SH * 2 + 1, 2 + i, SH + 2, c);
        }
      }
      if (v == 5 || v == 9) {
        if (i < SW) dp(SW - i, SH + 1, K);
        if (i < SW) dp(0, SH - i, c);
      }
      break;
    case 1:
      dl(i - 1, 1, i - 1, SH, K); dl(i, 1, i, SH, c);
      dl(i - 1, SH * 2 + 1, i - 1, SH + 2, K); dl(i, SH * 2 + 1, i, SH + 2, c);
      dp(1 + i, SH * 2 + 2, K); dp(1 + i, 0, K); dp(1 + i, SH + 1, K);
      break;
  }
}

// ---------- Flow morph ----------
static int dist2(int ax, int ay, int bx, int by) { return (ax - bx) * (ax - bx) + (ay - by) * (ay - by); }

void Cell::startFlow(uint8_t frames) {
  _mode = 2;
  _n = frames;
  _np = 0;

  int8_t sx[64], sy[64], tx[64], ty[64];
  int ns = 0, nt = 0;
  Bitmap tb;
  drawDigit(tb, _to);
  for (int y = 0; y < CELL_H; y++)
    for (int x = CELL_X0; x < CELL_X0 + CELL_W; x++) {
      if (_b.get(x, y) && ns < 64) { sx[ns] = x; sy[ns] = y; ns++; }
      if (tb.get(x, y) && nt < 64) { tx[nt] = x; ty[nt] = y; nt++; }
    }

  // Into or out of a blank cell: everything gathers at (or grows from) the centre.
  const int cx = SW / 2 + 1, cy = SH + 1;
  if (nt == 0) {
    for (int k = 0; k < ns && _np < MAX_PAIRS; k++) { _sx[_np] = sx[k]; _sy[_np] = sy[k]; _tx[_np] = cx; _ty[_np] = cy; _np++; }
    return;
  }
  if (ns == 0) {
    for (int k = 0; k < nt && _np < MAX_PAIRS; k++) { _sx[_np] = cx; _sy[_np] = cy; _tx[_np] = tx[k]; _ty[_np] = ty[k]; _np++; }
    return;
  }

  bool sUsed[64] = {false}, tDone[64] = {false};
  // 1. Pixels lit in both stay where they are.
  for (int t = 0; t < nt; t++)
    for (int s = 0; s < ns; s++)
      if (!sUsed[s] && sx[s] == tx[t] && sy[s] == ty[t]) {
        sUsed[s] = tDone[t] = true;
        _sx[_np] = sx[s]; _sy[_np] = sy[s]; _tx[_np] = tx[t]; _ty[_np] = ty[t]; _np++;
        break;
      }
  // 2. Every other target pixel is reached by the nearest free source pixel,
  //    or splits off the nearest source pixel if none are free.
  for (int t = 0; t < nt && _np < MAX_PAIRS; t++) {
    if (tDone[t]) continue;
    int best = -1, bestD = 1 << 30;
    for (int pass = 0; pass < 2 && best < 0; pass++)
      for (int s = 0; s < ns; s++) {
        if (pass == 0 && sUsed[s]) continue;
        int d = dist2(sx[s], sy[s], tx[t], ty[t]);
        if (d < bestD) { bestD = d; best = s; }
      }
    sUsed[best] = true;
    _sx[_np] = sx[best]; _sy[_np] = sy[best]; _tx[_np] = tx[t]; _ty[_np] = ty[t]; _np++;
  }
  // 3. Leftover source pixels merge into the nearest target pixel.
  for (int s = 0; s < ns && _np < MAX_PAIRS; s++) {
    if (sUsed[s]) continue;
    int best = 0, bestD = 1 << 30;
    for (int t = 0; t < nt; t++) {
      int d = dist2(sx[s], sy[s], tx[t], ty[t]);
      if (d < bestD) { bestD = d; best = t; }
    }
    _sx[_np] = sx[s]; _sy[_np] = sy[s]; _tx[_np] = tx[best]; _ty[_np] = ty[best]; _np++;
  }
}

static float easeInOut(float t) { return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2; }

void Cell::flowFrame(int k) {
  if (k >= _n) { drawDigit(_b, _to); return; }  // last frame is exactly the target
  float e = easeInOut((float)k / _n);
  _b.clear();
  for (int p = 0; p < _np; p++) {
    int x = (int)lroundf(_sx[p] + (_tx[p] - _sx[p]) * e);
    int y = (int)lroundf(_sy[p] + (_ty[p] - _sy[p]) * e);
    _b.set(x, y, true);
  }
}

}  // namespace morph
