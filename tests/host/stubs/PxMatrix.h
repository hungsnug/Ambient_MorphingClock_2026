#pragma once
#include <Adafruit_GFX.h>
// Host panel: records every pixel (RGB565) and the brightness.
class PxMATRIX; extern PxMATRIX* g_panel;
class PxMATRIX : public Adafruit_GFX { public:
  uint16_t fb[32][64] = {}; uint8_t bright = 255;
  PxMATRIX(uint16_t w,uint16_t h,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t,uint8_t):Adafruit_GFX(w,h){ g_panel=this; }
  void begin(uint8_t){} void display(uint16_t){} void setBrightness(uint8_t b){bright=b;}
  void drawPixel(int16_t x,int16_t y,uint16_t c) override { if(x>=0&&x<64&&y>=0&&y<32) fb[y][x]=c; } };

