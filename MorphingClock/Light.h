// Light sensor on A0 (LM393 module AO, or a GL5528 photoresistor divider).
#pragma once
#include <stdint.h>

void lightUpdate(uint32_t now);   // reads A0 every LIGHT_READ_MS and smooths it
float lightRaw();                 // smoothed reading 0..1024
