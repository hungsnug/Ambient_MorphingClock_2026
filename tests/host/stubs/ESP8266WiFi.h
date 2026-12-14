#pragma once
#include <Arduino.h>
enum WiFiMode_t { WIFI_OFF, WIFI_STA, WIFI_AP, WIFI_AP_STA };
enum wl_status_t { WL_IDLE_STATUS=0, WL_CONNECTED=3 };
struct ESP8266WiFiClass { bool mode(WiFiMode_t){return true;} wl_status_t begin(){return WL_IDLE_STATUS;} wl_status_t status(){return WL_CONNECTED;}
  IPAddress softAPIP(){return {};} IPAddress localIP(){return {};} bool hostname(const char*){return true;} String SSID() const {return String();}
  int32_t RSSI(){return 0;} bool setAutoReconnect(bool){return true;} void persistent(bool){} };
extern ESP8266WiFiClass WiFi;
extern std::string g_httpBody; extern size_t g_httpPos;
struct WiFiClient : Stream { int available() override {return (int)(g_httpBody.size()-g_httpPos);} int read() override {return g_httpPos<g_httpBody.size()?(uint8_t)g_httpBody[g_httpPos++]:-1;}
  int peek() override {return g_httpPos<g_httpBody.size()?(uint8_t)g_httpBody[g_httpPos]:-1;}
  size_t readBytes(char*b,size_t n) override {size_t k=0;while(k<n&&g_httpPos<g_httpBody.size())b[k++]=g_httpBody[g_httpPos++];return k;} };
