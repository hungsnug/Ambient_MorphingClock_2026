// Shared between the main sketch and the web UI.
#pragma once
#include <stdint.h>

void timerStart(uint32_t seconds);
void timerStop();
bool timerRunning();
uint32_t timerRemaining();
void settingsChanged(bool tzChanged, bool weatherChanged);   // apply new settings right away
