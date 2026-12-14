#pragma once
// Minimal stand-in for the ESP8266 Arduino core: signatures copied from core 3.x headers.
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <string>
#include <functional>
#include <memory>
#include <time.h>
#include <sys/time.h>
typedef uint8_t byte; typedef bool boolean;
#define ESP8266 1
#define LED_BUILTIN 2
#define OUTPUT 1
#define HIGH 1
#define LOW 0
#define A0 17
#define PROGMEM
#define PGM_P const char*
#define PSTR(s) (s)
#define pgm_read_byte(a) (*(const uint8_t*)(a))
#define pgm_read_word(a) (*(const uint16_t*)(a))
#define pgm_read_dword(a) (*(const uint32_t*)(a))
#define pgm_read_pointer(a) (*(void* const*)(a))
#define _swap_int16_t(a,b) {int16_t t=a;a=b;b=t;}
unsigned long millis(); void delay(unsigned long); void yield();
void pinMode(uint8_t,uint8_t); void digitalWrite(uint8_t,uint8_t); int analogRead(uint8_t);
// strlcpy comes from glibc >= 2.38
class __FlashStringHelper;
inline void optimistic_yield(uint32_t){}
#define radians(d) ((d)*0.017453292519943295)
class String { std::string s; public:
  String(const char*c=""):s(c?c:""){} String(const std::string& x):s(x){} String(int v):s(std::to_string(v)){}
  const char* c_str() const {return s.c_str();} unsigned length() const {return s.size();}
  int indexOf(char c,unsigned from=0) const {auto p=s.find(c,from);return p==std::string::npos?-1:(int)p;}
  String substring(unsigned a) const {return String(s.substr(a));} String substring(unsigned a,unsigned b) const {return String(s.substr(a,b-a));}
  long toInt() const {return atol(s.c_str());} bool operator==(const char*o) const {return s==o;} bool operator==(const String&o) const {return s==o.s;}
  String& operator+=(const String&o){s+=o.s;return *this;} bool concat(const char*c,size_t n){s.append(c,n);return true;} bool concat(char c){s+=c;return true;} bool concat(const char* c){s+=c;return true;} void reserve(size_t){} };
extern const String emptyString;
struct Print; struct Printable { virtual size_t printTo(Print&) const = 0; virtual ~Printable(){} };
struct Print { virtual size_t write(uint8_t)=0; virtual size_t write(const uint8_t*b,size_t n){for(size_t i=0;i<n;i++)write(b[i]);return n;}
  size_t print(const char*s){size_t n=0;while(*s)n+=write((uint8_t)*s++);return n;} size_t print(const String&s){return print(s.c_str());}
  size_t print(int v){return print(std::to_string(v).c_str());} size_t print(char c){return write((uint8_t)c);}
  size_t println(const char*s=""){return print(s)+write('\n');} size_t println(const Printable&){return 0;} size_t println(const String&s){return println(s.c_str());} size_t println(int v){return print(v);}
  size_t printf(const char*f,...) __attribute__((format(printf,2,3)));
  virtual ~Print(){} };
struct Stream : Print { virtual int available(){return 0;} virtual int read(){return -1;} virtual int peek(){return -1;}
  virtual size_t readBytes(char*,size_t){return 0;} size_t write(uint8_t) override {return 1;} using Print::write; void setTimeout(unsigned long){} };
struct HardwareSerial : Stream { void begin(unsigned long){} };
extern HardwareSerial Serial;
struct IPAddress : Printable { uint32_t a=0; String toString() const {return String("0.0.0.0");} size_t printTo(Print&) const override {return 0;} };
struct EspClass { uint32_t getFreeHeap(){return 0;} [[noreturn]] void restart(){abort();} };
extern EspClass ESP;
void setTZ(const char* tz);
void configTime(const char* tz, const char* server1, const char* server2 = nullptr, const char* server3 = nullptr);
