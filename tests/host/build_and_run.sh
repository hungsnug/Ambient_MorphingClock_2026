#!/bin/sh
# Builds the whole firmware for a Linux PC and runs the 21 checks in driver.cpp.
# Needs: g++, and clones of ArduinoJson (7.x) and Adafruit-GFX-Library next to this repo:
#   git clone https://github.com/bblanchon/ArduinoJson ../../../ArduinoJson
#   git clone https://github.com/adafruit/Adafruit-GFX-Library ../../../Adafruit-GFX-Library
set -e
cd "$(dirname "$0")"
SK=../../MorphingClock; GFX=${GFX:-../../../Adafruit-GFX-Library/src}; AJ=${AJ:-../../../ArduinoJson/src}
FL="-std=gnu++17 -O1 -w -Istubs -I$SK -I$GFX -I$AJ -DARDUINO=10819 -DARDUINOJSON_ENABLE_ARDUINO_STRING=1 -DARDUINOJSON_ENABLE_PROGMEM=0 -DARDUINOJSON_ENABLE_ARDUINO_STREAM=1 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=1"
mkdir -p obj
for f in $SK/*.cpp $GFX/Adafruit_GFX.cpp fake.cpp driver.cpp; do g++ $FL -include Arduino.h -c "$f" -o obj/$(basename "$f").o; done
g++ $FL -include Arduino.h -x c++ -c $SK/MorphingClock.ino -o obj/ino.o
g++ obj/*.o -Wl,--wrap=time -o clock
./clock 2>serial.log
python3 render.py   # frames.txt -> img/*.png, img/*.gif (needs Pillow)
