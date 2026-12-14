// MorphEngine: non-blocking, any-to-any digit morphing.
//
// Each digit is a small bitmap ("cell"). Every frame, every animating cell advances one step,
// so all six digits morph at the same time and loop() never blocks.
//
// Two styles:
//  - CLASSIC: Hari Wiguna's original hand-drawn morphs, replayed one step per frame. They were
//    designed for counting up, so each one is only used where it ends on a clean digit
//    (checked automatically at startup); every other transition falls back to FLOW.
//  - FLOW: works for any digit to any digit, including blank. Lit pixels are paired with target
//    pixels (pixels that are in both stay still) and glide there with ease-in-out.
//
// Plain C++ with no Arduino dependency, so it can be tested on a PC.
#pragma once
#include <stdint.h>

namespace morph {

const int SH = 6;            // segment height (Hari's segHeight)
const int SW = 6;            // segment width
const int CELL_X0 = -1;      // leftmost column a morph touches (erase column)
const int CELL_W = 10;       // columns -1 .. 8
const int CELL_H = 15;       // rows 0 .. 14 (0 = bottom)
const uint8_t BLANK = 10;    // "digit" with no segments lit
const int MAX_PAIRS = 96;

enum Style : uint8_t { STYLE_CLASSIC = 0, STYLE_FLOW = 1 };

struct Bitmap {
  uint16_t row[CELL_H];
  void clear();
  bool get(int x, int y) const;
  void set(int x, int y, bool on);
  bool equals(const Bitmap& o) const;
  int count() const;
};

void drawDigit(Bitmap& b, uint8_t v);           // static shape of 0-9, or BLANK
bool classicIsClean(uint8_t from, uint8_t to);  // valid after initTables()
void initTables();                              // call once at startup
int classicSteps(uint8_t to);

class Cell {
 public:
  Cell();
  void snap(uint8_t v);                         // show v immediately, no animation
  void setTarget(uint8_t v, Style style, uint8_t flowFrames);
  bool step();                                  // advance one frame; true if the bitmap changed
  bool animating() const { return _mode != 0; }
  uint8_t value() const { return _to; }
  const Bitmap& bitmap() const { return _b; }
  bool dirty;                                   // set when the bitmap changes; renderer clears it

 private:
  Bitmap _b;
  uint8_t _from, _to;
  uint8_t _mode;     // 0 idle, 1 classic, 2 flow
  int _i, _n;
  // flow
  int _np;
  int8_t _sx[MAX_PAIRS], _sy[MAX_PAIRS], _tx[MAX_PAIRS], _ty[MAX_PAIRS];
  void classicStep(int i);
  void startFlow(uint8_t frames);
  void flowFrame(int k);
  // Hari's drawing helpers, in digit coordinates
  void dp(int x, int y, bool on) { _b.set(x, y, on); }
  void dl(int x, int y, int x2, int y2, bool on);
};

}  // namespace morph
