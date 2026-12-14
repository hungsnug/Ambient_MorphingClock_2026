#include "Light.h"
#include "Config.h"
#include <Arduino.h>

static float smoothed = -1;
static uint32_t lastRead = 0;

void lightUpdate(uint32_t now) {
  if (now - lastRead < LIGHT_READ_MS) return;
  lastRead = now;
  int v = analogRead(LIGHT_PIN);
  // Exponential smoothing (~2 s time constant) so a passing shadow doesn't flicker the panel.
  smoothed = smoothed < 0 ? v : smoothed + (v - smoothed) * 0.12f;
}

float lightRaw() { return smoothed < 0 ? 0 : smoothed; }
