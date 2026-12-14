#pragma once
#include <ESP8266WiFi.h>
class HTTPClient { public: bool begin(WiFiClient &client, const String& url){return true;} int GET(){g_httpPos=0;return g_httpBody.empty()?-1:200;} void end(void){}
  void setTimeout(uint16_t){} void useHTTP10(bool = true){} WiFiClient& getStream(void){return c;} private: WiFiClient c; };
