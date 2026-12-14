// Timing measurements for hunting panel flicker. GET /api/perf returns them and starts again.
//
// The panel goes dim whenever the 2 ms refresh is late. gapMaxUs is the longest time between two
// refreshes, and each section below records how long that part of loop() held the CPU.
#pragma once
#include <stdint.h>

enum PerfSection : uint8_t { PS_NET = 0, PS_WEB, PS_LIGHT, PS_LOGIC, PS_STEP, PS_DIGITS, PS_ROWS, PS_WEATHER, PS_COUNT };

struct PerfData {
  uint32_t sinceMs;             // millis() when counting started
  uint32_t refreshes;           // refresh() calls
  uint32_t gapMaxUs;            // longest time between two refreshes
  uint32_t late4, late8, late16;   // gaps over 4, 8 and 16 ms
  uint32_t showMaxUs;           // longest single refresh
  uint32_t secMaxUs[PS_COUNT];  // longest run of each section
  uint32_t secLate[PS_COUNT];   // late refreshes (> 4 ms) first seen in or right after each section
};

extern PerfData perf;
extern volatile uint8_t perfSection;

void perfReset();
void perfRefreshStart(uint32_t us);   // called by the panel refresh
void perfRefreshEnd(uint32_t us);

// Marks the part of loop() that is running until the end of the scope.
#ifdef ARDUINO
class PerfScope {
 public:
  explicit PerfScope(PerfSection s);
  ~PerfScope();
 private:
  uint8_t _s;
  uint32_t _t0;
};
#else   // PC tests: no timing
struct PerfScope { explicit PerfScope(PerfSection) {} ~PerfScope() {} };
#endif
