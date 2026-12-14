#pragma once
#include <Arduino.h>
typedef enum { OTA_AUTH_ERROR, OTA_BEGIN_ERROR } ota_error_t;
class ArduinoOTAClass { public: typedef std::function<void(void)> THandlerFunction; typedef std::function<void(ota_error_t)> THandlerFunction_Error;
  void setHostname(const char*){} void setPassword(const char*){} void onStart(THandlerFunction){} void onEnd(THandlerFunction){}
  void onError(THandlerFunction_Error){} void begin(bool useMDNS = true){} void handle(){} };
extern ArduinoOTAClass ArduinoOTA;
struct MDNSResponder { bool addService(const char*, const char*, uint16_t){return true;} }; extern MDNSResponder MDNS;
