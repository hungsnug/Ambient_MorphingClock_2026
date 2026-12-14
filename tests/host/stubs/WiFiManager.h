#pragma once
#include <Arduino.h>
class WiFiManager { public:
  void setTitle(String){} void setConfigPortalTimeout(unsigned long){} String getWiFiSSID(bool persistent = true){return String();} bool getWiFiIsSaved(){return false;}
  void setAPCallback(std::function<void(WiFiManager*)>){} bool setHostname(const char*){return true;}
  boolean startConfigPortal(char const*, char const* = NULL){return true;} };
