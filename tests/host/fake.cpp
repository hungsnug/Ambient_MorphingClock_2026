// Fake ESP8266 core for running the firmware on a PC.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>
#include <PxMatrix.h>
#include <coredecls.h>
#include <cstdarg>
uint64_t g_ms = 0; time_t g_epoch0 = 0; int g_light = 500;
std::string g_httpBody; size_t g_httpPos = 0;
PxMATRIX* g_panel = nullptr;
const String emptyString;
HardwareSerial Serial; EspClass ESP; ESP8266WiFiClass WiFi; ArduinoOTAClass ArduinoOTA; MDNSResponder MDNS; FS LittleFS;
unsigned long millis(){ return (unsigned long)g_ms; }
void delay(unsigned long d){ g_ms += d; }
void yield(){}
void pinMode(uint8_t,uint8_t){} void digitalWrite(uint8_t,uint8_t){}
int analogRead(uint8_t){ return g_light; }
size_t Print::printf(const char* f, ...){ va_list a; va_start(a,f); int n=vfprintf(stderr,f,a); va_end(a); return n; }
void setTZ(const char* tz){ setenv("TZ", tz, 1); tzset(); }
void configTime(const char* tz, const char*, const char*, const char*){ setTZ(tz); }
static BoolCB sntpCb;
void settimeofday_cb(BoolCB&& cb){ sntpCb = cb; cb(true); }
void settimeofday_cb(const BoolCB& cb){ sntpCb = cb; cb(true); }
void settimeofday_cb(const TrivialCB&){}
extern "C" time_t __wrap_time(time_t* t){ time_t v = g_epoch0 + (time_t)(g_ms / 1000); if (t) *t = v; return v; }
