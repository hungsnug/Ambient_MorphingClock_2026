// Settings web page at http://<hostname>.local (default http://morphclock.local)
//   GET  /                 settings page
//   GET  /api/settings     settings as JSON
//   POST /api/settings     JSON body with any subset of keys
//   GET  /api/status       live status (time, light sensor, brightness, weather, WiFi, memory)
//   POST /api/calibrate    ?point=dark|bright  store the current light reading
//   POST /api/timer        ?seconds=N to start, ?stop=1 to stop
//   POST /api/restart
//   GET/POST /update       firmware upload (.bin from Arduino IDE: Sketch > Export compiled binary)
#pragma once

void webBegin();
void webLoop();
