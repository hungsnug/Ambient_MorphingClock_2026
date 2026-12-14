// Animated 14x8 weather scenes for the Remix top row.
#pragma once
#include <stdint.h>

#define WA_W 14
#define WA_H 8
#define WA_FRAME_MS 100

// Draws frame f of the scene for an Open-Meteo WMO code into out (RGB565, row by row).
void weatherAnimFrame(int code, bool isDay, int f, uint16_t* out);
