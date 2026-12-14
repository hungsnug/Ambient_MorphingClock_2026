// WiFi (with the setup-portal fallback), time sync, OTA updates, mDNS name.
#pragma once
#include <stdint.h>

void netBegin();          // blocks until WiFi is connected (showing setup screens on the panel)
void netLoop();
bool timeValid();         // true once SNTP has set the clock
void applyTimezone();     // after settings.tz changes
bool otaInProgress();
uint32_t lastTimeSync();  // millis() of the last SNTP update, 0 if never
