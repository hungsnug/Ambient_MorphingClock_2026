# Morphing Clock v2 (branch `v2`)

Built on the `wifi-fallback` branch. Same ESP8266 board, same panel, same wiring; one optional
light sensor added.

## Panel profiles and lunar date (after 2.1.0; the firmware still reports 2.1.0)

- `PANEL_PROFILE` in `Config.h` picks the panel. `1`: this project's panel (`GGBBRR`) with the lunar date. `2`: a standard `RRGGBB` panel with dead blue LEDs in the digit area, so the digits never use blue (the rows keep every colour).
- Lunar date (âm lịch, `Lunar.h/.cpp`, Ho Ngoc Duc's algorithm at UTC+7): every 5 s the bottom row switches between the weekday and date and `ÂM LỊCH 8/11`. An `N` after the month marks a leap month. `/api/lunar?d=&m=&y=` returns the lunar date for any day.

## 2.1.0

- Weather loads in the background (`BgGet.h/.cpp`), so a slow server no longer freezes the clock.
- Built for 160 MHz.
- Removed the Classic rows and their settings (`layout`, `topRow`, `bottomRow`, `dateFmt`, `textColor`), and the unused pressure and daily min/max data.
- The top and bottom rows are drawn separately.

## What's new
- **New morph engine.** All six digits morph at the same time and `loop()` never blocks (the
  original morphed one digit after another; at midnight the last digit landed ~1.3 s late).
  - *Classic*: Hari's original animations, replayed one step per frame, frame-for-frame identical
    to the original (checked on all 35 transitions where they end cleanly; this includes all 15
    a 24 h / 12 h clock uses).
  - *Flow*: any digit to any digit, including blank. Pixels that stay lit don't move; the others
    glide to their new place. Used automatically wherever Classic would leave stray pixels
    (countdown timer, jumps after a time sync).
- **Settings web page** at `http://morphclock.local` (or the IP shown on the panel after WiFi
  connects). No more double-reset to change the time zone.
- **Real time zones with daylight saving** (POSIX TZ strings) via the ESP8266's built-in SNTP.
  The hand-written NTP code is gone. Default: Vietnam (`<+07>-7`).
- **Updates over WiFi**: Arduino IDE network port (ArduinoOTA), or upload a `.bin` at
  `http://morphclock.local/update`. Set an update password on the web page.
- **Automatic brightness** from a light sensor on A0, with one-tap calibration on the web page,
  eased so it never jumps.
- **Night mode**: time window, its own brightness, optional all-red display.
- **Top and bottom rows**: date (English, Vietnamese `T3 08/12`, or ISO) and current weather
  from Open-Meteo (free, no key) with a small icon.
- **Colour themes**: solid, gradient, moving rainbow, day cycle (colour follows the time of day),
  plus an optional rainbow sweep at the top of every hour.
- **Countdown timer** (start/stop from the web page), flashes "TIME UP" for 30 s.
- 12 h mode can hide the leading zero (` 9:30`); optional blinking colon.

## Light sensor (optional)
The panel uses every free GPIO on the NodeMCU, so only the analog pin A0 is left: the sensor must
have an **analog** output.
- **LM393 light sensor module, 4-pin** (thegioiic.com code IC3032): VCC → **3V3**, GND → GND,
  **AO → A0**. Don't use the 3-pin version (digital output only).
- Or a **GL5528** photoresistor (IC1421) from 3V3 to A0, plus a 10 kΩ resistor from A0 to GND.

Power it from 3V3, not 5V, so A0 never sees more than 3.3 V. Then on the web page: Brightness →
tick *Automatic*, darken the room and tap *save as dark point*, light it and tap *save as bright point*.

## Libraries
Everything from the library update below, plus these, which ship with the ESP8266 core:
ESP8266WebServer, ESP8266HTTPUpdateServer, ESP8266HTTPClient, ArduinoOTA, ESP8266mDNS, LittleFS.
Board: NodeMCU 1.0, **CPU 160 MHz** recommended (the panel refresh takes a lot of CPU),
Flash "4MB (FS:1MB OTA:~1019KB)".

## First boot after flashing v2
Settings from v1 (time zone, 12/24 h) are converted automatically. WiFi credentials are kept.
After WiFi connects, the panel shows the IP address for 3 s; open it (or http://morphclock.local).

## Files
| File | What it does |
|---|---|
| `MorphingClock.ino` | Setup and the non-blocking main loop |
| `MorphEngine.*` | Digit bitmaps, Classic and Flow morphs (no Arduino code: testable on a PC) |
| `Display.*` | Panel driver, themes, colons, text rows, weather icons, message screens |
| `ClockLogic.*` | Digits, dates, night window, brightness curve, weather icons (pure functions) |
| `Net.*` | WiFi with setup-portal fallback, SNTP time, OTA, mDNS |
| `WebUI.*`, `WebPage.h` | Settings page and JSON API |
| `Settings.*` | Settings, JSON load/save (LittleFS), v1 migration |
| `Weather.*`, `Light.*` | Open-Meteo client, light sensor |
| `Config.h` | Pins, defaults, timings |

## How it was checked
No board here, so it was built two ways on a PC:
1. Syntax check of every file with `-Wall -Wextra` against signatures copied from ESP8266 core
   3.x, PxMatrix 1.8.2, ArduinoJson 7, WiFiManager 2.0.17 and Adafruit GFX: no errors, no warnings.
2. The whole firmware compiled and run on a PC (real Adafruit GFX text rendering, simulated clock,
   light sensor and network). 21 automated checks pass: midnight with all digits morphing at once,
   12 h blank digit, countdown, auto brightness, night red, DST jump (US Eastern 01:59:59 → 03:00:00),
   weather and date rows, and no stray pixels after message screens (that check found and fixed a
   real bug).

The first real upload to the board is still the final test.

---

# Branch `wifi-fallback`: change the WiFi name and password when the old network is gone

On `main` (and in the original), if the saved WiFi can't be found, WiFiManager quietly opens its
setup portal while the panel still says "Connecting", so you never see the AP name and password.
It also waits there forever, even after the old router comes back (for example after a power cut,
when the clock boots faster than the router).

On this branch, at power-up:

1. **Connecting / <saved network name>**: tries the saved network for 20 s.
2. If it isn't found: **No WiFi: / <network name> / Setup...** for 3 s, then the panel shows
   **AP: MorphClk / Pw: HariFun / 192.168.4.1**.
3. Join the `MorphClk` WiFi from a phone (password `HariFun`). The setup page opens by itself,
   or browse to 192.168.4.1. Pick the new network, type its password, and save. The time zone
   and 24 h fields are on the same page.
4. If nobody uses the setup page for 3 minutes, the clock goes back to step 1 with the saved
   network and keeps cycling until one of the two works. The timer restarts whenever the page
   is used, so it won't close while you're typing.

A double reset, or a board with no saved network yet, goes straight to step 2. The built-in LED
is on while the portal is open. To change the timings, edit `WIFI_CONNECT_TIMEOUT_S` and
`PORTAL_TIMEOUT_S` near the top of `NTPClient.cpp`.

Once running, the clock behaves as on `main`: if WiFi drops, it keeps time from the last sync
and the ESP8266 reconnects automatically when the same network returns. To switch networks
while it is running, power-cycle it or double-reset it.

---

# Morphing Clock: library update (Dec 2026)

Hari Wiguna's 2018 sketch, updated to compile and run with current libraries.
Target board: ESP8266 (NodeMCU 1.0 / Wemos D1 mini) with a 64x32 HUB75 panel.

## Install these (Arduino IDE / arduino-cli)

| Library / core | Version checked | Notes |
|---|---|---|
| ESP8266 Arduino core | 3.1.x | Boards Manager URL: `https://arduino.esp8266.com/stable/package_esp8266com_index.json` |
| PxMatrix (2dom) | 1.8.2 | Also needs **Adafruit GFX Library** and **Adafruit BusIO** |
| ArduinoJson (Benoit Blanchon) | 7.x | v5/v6 code no longer compiles against it |
| WiFiManager (tzapu) | 2.0.17 | |
| DoubleResetDetector (datacute) | 1.0.3 | |

Board settings: NodeMCU 1.0 (ESP-12E), 80 MHz, Flash size "4MB (FS:1MB OTA:~1019KB)".

## What broke, and what changed

### Would not compile
- **ArduinoJson 5 to 7**: `StaticJsonBuffer`, `JsonObject&`, `.success()` and `.printTo()` were removed. Now uses `JsonDocument`, `deserializeJson` and `serializeJson`.
- **`-Werror=return-type`** (ESP8266 core 3.x): `sendNTPpacket()` was declared `unsigned long` but returned nothing, and `ReadCurrentEpoch()` had a branch with no return value. The first is now `void`; the second returns 0 when no packet has arrived.
- **`timezone` name clash**: the global `char timezone[]` collides with POSIX `long timezone` from `<time.h>`. Renamed to `tzHours`. The config file key is still `"timezone"`.
- **`B11111100`-style binary macros**: replaced with standard `0b11111100` literals.

### Compiled but wrong
- **Blank panel with PxMatrix 1.8**: `#define double_buffer` now turns on real double buffering. Drawing goes to a hidden back buffer that only appears after `showBuffer()`, which the sketch never calls. The define was also only in the `.ino`, so `Digit.cpp` and `NTPClient.cpp` saw a different `PxMATRIX` class layout (an ODR violation that can corrupt memory). Removed; the incremental morph drawing needs a single buffer.
- **Midnight glitch (original bug)**: the hours-tens `2 -> 0` morph left the `0` missing its bottom-right pixel from 00:00 until 10:00. One-line fix in `Morph0()`. A frame-by-frame regression test on all 90 digit transitions (729 frames) shows this is the only change to the animation.
- **Buffer overflow in the setup portal**: `timezone[5]` and `military[3]` received up to 5 and 3 characters plus the terminating NUL. Buffers are now sized correctly and copied with `strlcpy`.
- **Null-pointer `strcpy`** when a key was missing from `config.json`. It now falls back to an empty string.
- **Filesystem mount failure skipped WiFi setup** (early `return` in `Setup`). The clock now continues with default settings.

### Library migrations
- **SPIFFS to LittleFS** (SPIFFS is deprecated in core 3.x). The first boot after flashing formats the filesystem, so **double-reset once and re-enter the time zone and 24 h setting**. Saved WiFi credentials are not affected.
- `.vscode/arduino.json`: old menu keys (`CpuFrequency`, `FlashSize`) became `xtal`, `baud`, `eesz`; board set to `nodemcuv2`. Change it back to `nodemcu` if you really have a NodeMCU 0.9.

### Small improvements
- **Fractional time zones**: enter `5.5` (India), `5.75` (Nepal) or `-3.5`. Plain integers work as before.
- **24 h setting**: `n` (lowercase) is now accepted as well as `N`.
- **millis() rollover**: NTP timing compares elapsed time, so re-sync keeps working past 49.7 days of uptime.
- **NTP**: stale replies are flushed before each request, and a failed DNS lookup no longer sends a packet to 0.0.0.0.
- `configModeCallback` is now registered, so the auto-connect fallback portal also clears the double-reset flag, as its comment intended.
- ESP32: the display ISR called `displayTestPattern()` by mistake, and the timer code is updated for ESP32 core 3.x. The WiFi/NTP code is still ESP8266-only, so the sketch stops with a clear `#error` on ESP32.

## Not changed
Pin mapping, layout, colours, animation timing (`animSpeed` 30 ms), the NTP server, the portal AP name and password, and the 12/24 h behaviour.
