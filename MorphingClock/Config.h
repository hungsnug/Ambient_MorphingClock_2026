// Build-time configuration. Everything else is set from the web page (http://morphclock.local).
#pragma once

#define FW_VERSION "2.1.0"

// ---- LED panel (64x32 HUB75, 1/16 scan) on NodeMCU / Wemos D1 mini ----
// Same wiring as Hari Wiguna's original. R1 -> D7 (GPIO13), CLK -> D5 (GPIO14) via hardware SPI.
#define P_LAT 16   // D0
#define P_A   5    // D1
#define P_B   4    // D2
// Two wirings are in use. Pick the one the board really has, or the panel stays dark:
//   1 = C on D8, OE on D3
//   2 = C on RX, OE on D8, D3 and D4 empty
#define PANEL_WIRING 1
// Why wiring 2 exists, seen on one ESP and panel:
// D3 and D4 must be HIGH at power-on; with a panel wire on either one the board did not start
// (boot mode 1 or 2). Measured to GND, panel off: OE 4k, STB/LAT 10k, C 1.7M.
// D8 must be LOW at power-on, so OE is fine there. RX has no start-up rule, but it is also the
// USB upload line: unplug C from RX if an upload fails.
// Leave E unconnected: on many 64x32 panels that connector position is GND.
#if PANEL_WIRING == 1
#define P_C   15   // D8
#define P_OE  0    // D3
#else
#define P_C   3    // RX
#define P_OE  15   // D8
#endif
#define P_D   12   // D6
#define P_E   2    // D4, not wired; PxMatrix only drives E at 1/32 scan
#define PANEL_W 64
#define PANEL_H 32
#define PANEL_SCAN 16
#define PANEL_SHOW_TIME 70        // µs per row, as in the original
// Which panel this build is for. Build each clock with its own number.
//   1 = main clock: its panel's colour channels are rotated (red lit green, green lit blue,
//       blue lit red, seen 2026-12-11); GGBBRR undoes that.
//   2 = repaired panel (74HC chip replaced 2026-12-16): standard colour order. Some blue LEDs
//       in the digit area are dead, so the digits never use blue. Everything else is normal.
#define PANEL_PROFILE 1
#if PANEL_PROFILE == 2
#define PANEL_COLOR_ORDER RRGGBB
#define DIGITS_NO_BLUE 1
#define LUNAR_DATE 0
#else
#define PANEL_COLOR_ORDER GGBBRR
#define DIGITS_NO_BLUE 0
#define LUNAR_DATE 1      // the bottom row and "AM LICH" with the lunar date take turns every 5 s
#endif

// ---- Light sensor ----
// LM393 4-pin module (thegioiic IC3032): VCC -> 3V3, GND -> GND, AO -> A0.
// Or a GL5528 photoresistor from 3V3 to A0 with 10 kΩ from A0 to GND.
#define LIGHT_PIN A0
#define LIGHT_READ_MS 250         // reading A0 much more often than every ~5 ms disturbs WiFi on the ESP8266

// ---- WiFi setup portal ----
#define AP_NAME "MorphClk"
#define AP_PASSWORD "morphclk"     // WiFiManager 2.x needs 8+ characters; the panel shows at most 8
#define WIFI_CONNECT_TIMEOUT_S 20 // try the saved network this long
#define PORTAL_TIMEOUT_S 180      // then the setup portal, then retry the saved network

// ---- Defaults for a fresh board (all changeable on the web page) ----
#define DEFAULT_TZ "<+07>-7"      // Vietnam. POSIX TZ string, includes daylight-saving rules where they apply
#define DEFAULT_LAT 10.82f        // weather location: Ho Chi Minh City
#define DEFAULT_LON 106.63f
#define DEFAULT_HOSTNAME "morphclock"

// ---- Double reset (opens the setup portal) ----
#define DRD_TIMEOUT 10
#define DRD_ADDRESS 0

#define NTP_SERVER_1 "pool.ntp.org"
#define NTP_SERVER_2 "time.google.com"
#define WEATHER_EVERY_MS (15UL * 60UL * 1000UL)
