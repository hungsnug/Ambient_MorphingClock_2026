# Morphing Clock v2

A WiFi clock for an ESP8266 NodeMCU and a P4 64x32 HUB75 LED panel (1/16 scan). The digits morph from one number to the next.

## Features

- Time from the internet, with time zones and daylight saving
- Top row: temperature, animated weather and humidity (Open-Meteo, no key needed)
- Bottom row: Vietnamese weekday (THU 2 to THU 7, CN) and the date, taking turns with the lunar date (ÂM LỊCH)
- Settings page at `http://morphclock.local`: colours, brightness, night mode, countdown timer, weather location
- Automatic brightness from a light sensor on A0
- Firmware updates over WiFi

Open `docs/weather-preview.html` in a browser to see every weather animation.

## Wiring

| Panel | NodeMCU | Panel | NodeMCU |
|---|---|---|---|
| R1 | D7 | LAT (STB) | D0 |
| CLK | D5 | A | D1 |
| C | D8 | B | D2 |
| OE | D3 | D | D6 |

The table shows the signals the NodeMCU drives. The panel's other colour inputs are chained from its own output connector, as in Hari Wiguna's guide linked below. E is not used.

- `PANEL_WIRING` in `MorphingClock/Config.h` selects the pins. `1` is the table above. `2` is C on RX and OE on D8, for boards that don't start with a panel wire on D3. The wrong choice leaves the panel dark.
- The panel needs its own 5 V supply. Connect its GND to the NodeMCU's GND. Never give it 12 V.
- Light sensor (LM393 module): VCC to **3V3**, GND to GND, AO to A0.
- `PANEL_PROFILE` in `MorphingClock/Config.h` picks the panel. `1` is this project's panel (colour order `GGBBRR`, with the lunar date). `2` is a standard `RRGGBB` panel whose digits never use blue. If the colours are swapped, change `PANEL_COLOR_ORDER` in your profile.

## Box and parts list

- `box/BOM.csv`: every part, with quantities and shop links
- `box/PRINT_256/`: the four STL files to print, one per plate, on a 256 mm printer, with `PRINT_SETTINGS.md` (PETG settings that limit warping) and Bambu Studio presets
- `box/SolidWorks/`: the box as SolidWorks, STEP and STL files
- `box/BuildP4Box.cs`: the script that builds the parts in SolidWorks (run `build_solidworks.ps1`; its paths may need changing on your PC)

The finished box is about 265 x 137 x 57 mm. `p4_shell` and `p4_bezel` are the unsplit versions.

The box hangs on two screws 120 mm apart. Air enters through slots in the bottom and leaves through slots in the top, so keep both sides clear. Inside are zip-tie anchors for the sensor, NodeMCU and power wires. A first PETG print warped at the corners and its zip-tie tunnels sagged shut; this version has rounded corners, more clearance for the panel, a 3 mm bezel, no supports and diamond-shaped tie tunnels, but has not been printed yet. Print `2_p4_shell_right.stl` first and check that your parts fit.

The DC jack in the parts list is rated for only 0.5 A, less than the panel can draw. Use a higher-rated one of the same size if you can.

## Build

Board package: `esp8266` 3.1.2. Board: NodeMCU 1.0 (ESP-12E), 4 MB flash with 1 MB file system, CPU at 160 MHz.

Libraries (Arduino Library Manager):

| Library | Version |
|---|---|
| PxMatrix LED MATRIX library | 1.8.1 |
| Adafruit GFX Library | 2.0.0 |
| Adafruit BusIO | 1.17.4 |
| ArduinoJson | 7.4.3 |
| WiFiManager | 2.0.17 |
| DoubleResetDetector | 1.0.3 |

```
arduino-cli compile --fqbn esp8266:esp8266:nodemcuv2:xtal=160,eesz=4M1M MorphingClock
```

## First start

Join the WiFi network `MorphClk` (password `morphclk`), open `http://192.168.4.1` and choose your WiFi. Press reset twice within 10 seconds to open this setup again.

## Credits

- [Hari Wiguna](https://www.instructables.com/id/Morphing-Digital-Clock/): the original Morphing Clock (HariFun #166) and its digit animations
- lmirel: MorphingClockRemix, the source of the tiny font and the row layout
- Dominic Buchstaller: PxMatrix
- Weather data by [Open-Meteo](https://open-meteo.com)

The original 2018 code is kept in `Latest/`. See `MorphingClock/CHANGES.md` for how v2 differs from the original.
