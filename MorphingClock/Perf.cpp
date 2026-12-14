#include "Perf.h"
#ifdef ARDUINO
#include <Arduino.h>
#include <string.h>

PerfData perf;
volatile uint8_t perfSection = PS_NET;
static uint32_t lastStart = 0;
static bool skipGap = true;   // the gap that spans a reset is not a real measurement

void perfReset() {
  memset(&perf, 0, sizeof(perf));
  perf.sinceMs = millis();
  skipGap = true;
}

void perfRefreshStart(uint32_t us) {
  uint32_t gap = us - lastStart;
  lastStart = us;
  perf.refreshes++;
  if (skipGap) { skipGap = false; return; }
  if (gap > perf.gapMaxUs) perf.gapMaxUs = gap;
  if (gap > 4000) { perf.late4++; perf.secLate[perfSection]++; }
  if (gap > 8000) perf.late8++;
  if (gap > 16000) perf.late16++;
}

void perfRefreshEnd(uint32_t us) {
  uint32_t d = us - lastStart;
  if (d > perf.showMaxUs) perf.showMaxUs = d;
}

PerfScope::PerfScope(PerfSection s) : _s(s), _t0(micros()) { perfSection = s; }
PerfScope::~PerfScope() {
  uint32_t d = micros() - _t0;
  if (d > perf.secMaxUs[_s]) perf.secMaxUs[_s] = d;
}
#endif
