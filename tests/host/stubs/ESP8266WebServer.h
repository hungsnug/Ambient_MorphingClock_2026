#pragma once
#include <ESP8266WiFi.h>
enum HTTPMethod { HTTP_ANY, HTTP_GET, HTTP_HEAD, HTTP_POST };
class ESP8266WebServer { public: typedef std::function<void(void)> THandlerFunction; ESP8266WebServer(int){}
  void begin(){} void handleClient(){} void on(const char*, HTTPMethod, THandlerFunction){} void onNotFound(THandlerFunction){}
  const String& arg(const String& name) const {return emptyString;} bool hasArg(const String& name) const {return false;}
  void send(int code, const char* content_type = NULL, const String& content = emptyString){} void send_P(int code, PGM_P content_type, PGM_P content){} };
