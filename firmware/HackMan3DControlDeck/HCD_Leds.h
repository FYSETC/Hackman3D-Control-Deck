#pragma once

#include <Arduino.h>

namespace HcdLeds {

void begin();
void update();
void setPcConnected(bool connected);
void setKeyPressed(uint8_t keyIndex, bool pressed);
void setFeedbackHoldMs(uint16_t durationMs);
void setConnectionBrightness(uint8_t percentage);
void setFeedbackBrightness(uint8_t percentage);
void setRgbConfig(
    bool nightEnabled,
    uint8_t nightR,
    uint8_t nightG,
    uint8_t nightB,
    bool dayEnabled,
    uint8_t dayR,
    uint8_t dayG,
    uint8_t dayB,
    uint8_t ledCount);
void setKeyPressColor(uint8_t keyIndex, uint8_t red, uint8_t green, uint8_t blue);

}  // namespace HcdLeds
