# Tests (run on a PC, not part of the sketch)
- `host/build_and_run.sh`: compiles the complete firmware for Linux against stub versions of the
  ESP8266 core (real Adafruit GFX and ArduinoJson), runs it with a simulated clock, light sensor
  and network, and checks 21 behaviours. Also writes LED-panel images of what the clock shows.
- `engine_vs_original.cpp`: Classic morphs vs Hari's original Digit.cpp, frame by frame
  (build with the original Digit.cpp from the `main` branch).
- `simulator/`: the browser simulator (template + JS engine) and `parity.js`, which compares the JS
  engine with frames dumped from the C++ engine.
