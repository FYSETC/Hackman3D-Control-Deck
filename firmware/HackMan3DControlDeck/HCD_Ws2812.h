#pragma once

#include <Arduino.h>

namespace HcdWs2812 {

// Drive a short WS2812B chain. Colors are sent in GRB order.
void begin(uint8_t pin, uint8_t ledCount);
void setCount(uint8_t ledCount);
uint8_t count();
void clear();
void setPixel(uint8_t index, uint8_t red, uint8_t green, uint8_t blue);
void show();

}  // namespace HcdWs2812
