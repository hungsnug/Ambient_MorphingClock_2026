#pragma once
#include <Arduino.h>
struct File : Stream { explicit operator bool() const {return true;} size_t size(){return 0;} void close(){} };
struct FS { bool begin(){return true;} File open(const char*, const char*){return File();} bool remove(const char*){return true;} bool rename(const char*,const char*){return true;} };
extern FS LittleFS;
