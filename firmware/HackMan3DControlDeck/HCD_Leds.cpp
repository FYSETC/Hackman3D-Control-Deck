#include "HCD_Leds.h"

#include <Arduino.h>

#include "HCD_Config.h"
#include "HCD_Ws2812.h"

namespace {

bool pcConnected = false;
bool feedbackPixelsDirty = true;
uint16_t feedbackHoldMs = HcdConfig::DEFAULT_FEEDBACK_HOLD_MS;
uint8_t connectionDuty = 255;
uint8_t feedbackDuty = 255;

bool nightEnabled = false;
bool dayEnabled = true;
uint8_t nightColor[3] = {0xFF, 0x08, 0x7F};
uint8_t dayColor[3] = {0xFF, 0x08, 0x7F};
uint8_t keyPressed[HcdConfig::KEY_COUNT] = {};
uint8_t keyPressColor[HcdConfig::KEY_COUNT][3];

// 0 = idle, odd = on, even = off (three flashes: phases 1..6).
uint8_t connectFlashPhase = 0;
bool connectFlashPending = false;
unsigned long connectFlashAt = 0;
unsigned long connectFlashArmedAt = 0;

uint8_t gateLevel(bool on) {
  return (on == HcdConfig::MOSFET_GATE_ACTIVE_HIGH) ? HIGH : LOW;
}

void configureGate(uint8_t pin) {
  digitalWrite(pin, gateLevel(false));
  pinMode(pin, OUTPUT);
}

void writeGate(uint8_t pin, bool on) { digitalWrite(pin, gateLevel(on)); }

void writePwmGate(uint8_t pin, bool on, uint8_t duty, unsigned long phase) {
  if (!on || duty == 0) {
    writeGate(pin, false);
  } else if (duty == 255) {
    writeGate(pin, true);
  } else {
    const unsigned long onTime =
        (HcdConfig::LED_PWM_PERIOD_US * static_cast<unsigned long>(duty)) / 255UL;
    writeGate(pin, phase < onTime);
  }
}

uint8_t scaleChannel(uint8_t value) {
  return static_cast<uint8_t>((static_cast<uint16_t>(value) * feedbackDuty) / 255U);
}

void updateFeedbackPixels();

void modeIdleColor(uint8_t* red, uint8_t* green, uint8_t* blue) {
  if (nightEnabled) {
    *red = scaleChannel(nightColor[0]);
    *green = scaleChannel(nightColor[1]);
    *blue = scaleChannel(nightColor[2]);
    return;
  }
  if (dayEnabled) {
    *red = scaleChannel(dayColor[0]);
    *green = scaleChannel(dayColor[1]);
    *blue = scaleChannel(dayColor[2]);
    return;
  }
  *red = 0;
  *green = 0;
  *blue = 0;
}

void pixelColorForKey(uint8_t keyIndex, uint8_t* red, uint8_t* green, uint8_t* blue) {
  if (keyIndex < HcdConfig::KEY_COUNT && keyPressed[keyIndex]) {
    *red = scaleChannel(keyPressColor[keyIndex][0]);
    *green = scaleChannel(keyPressColor[keyIndex][1]);
    *blue = scaleChannel(keyPressColor[keyIndex][2]);
    return;
  }
  modeIdleColor(red, green, blue);
}

void startConnectFlash() {
  connectFlashPending = false;
  connectFlashPhase = 1;
  connectFlashAt = millis();
  feedbackPixelsDirty = true;
  updateFeedbackPixels();
}

void updateConnectFlash() {
  if (connectFlashPending &&
      (millis() - connectFlashArmedAt) >= HcdConfig::CONNECT_FLASH_RGB_WAIT_MS) {
    startConnectFlash();
  }

  if (connectFlashPhase == 0) {
    return;
  }

  const bool flashOnStep = (connectFlashPhase % 2) == 1;
  const uint16_t stepMs = flashOnStep ? HcdConfig::CONNECT_FLASH_ON_MS
                                     : HcdConfig::CONNECT_FLASH_OFF_MS;
  if ((millis() - connectFlashAt) < stepMs) {
    return;
  }

  connectFlashAt = millis();
  ++connectFlashPhase;
  if (connectFlashPhase > 6) {
    connectFlashPhase = 0;
  }
  feedbackPixelsDirty = true;
}

void updateFeedbackPixels() {
  (void)feedbackHoldMs;
  if (!feedbackPixelsDirty) {
    return;
  }
  feedbackPixelsDirty = false;

  const uint8_t ledCount = HcdWs2812::count();
  const bool flashOn =
      connectFlashPhase >= 1 && connectFlashPhase <= 6 && (connectFlashPhase % 2) == 1;
  const bool flashOff =
      connectFlashPhase >= 1 && connectFlashPhase <= 6 && (connectFlashPhase % 2) == 0;
  // Stay dark until the connect flash starts (pending) and while disconnected.
  const bool forceOff = connectFlashPending || !pcConnected;

  uint8_t flashRed = 0;
  uint8_t flashGreen = 0;
  uint8_t flashBlue = 0;
  if (flashOn) {
    modeIdleColor(&flashRed, &flashGreen, &flashBlue);
  }

  for (uint8_t index = 0; index < ledCount; ++index) {
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;
    if (forceOff || flashOff) {
      // Keep pixels off.
    } else if (flashOn) {
      red = flashRed;
      green = flashGreen;
      blue = flashBlue;
    } else {
      pixelColorForKey(index, &red, &green, &blue);
    }
    HcdWs2812::setPixel(index, red, green, blue);
  }
  HcdWs2812::show();
}

void updateConnectionGate() {
  const unsigned long phase = micros() % HcdConfig::LED_PWM_PERIOD_US;
  writePwmGate(
      HcdConfig::CONNECTION_MOSFET_GATE_PIN,
      pcConnected,
      connectionDuty,
      phase);
}

void initDefaultPressColors() {
  for (uint8_t index = 0; index < HcdConfig::KEY_COUNT; ++index) {
    keyPressed[index] = false;
    keyPressColor[index][0] = 0x00;
    keyPressColor[index][1] = 0x00;
    keyPressColor[index][2] = 0xFF;
  }
}

}  // namespace

namespace HcdLeds {

void begin() {
  configureGate(HcdConfig::CONNECTION_MOSFET_GATE_PIN);
  initDefaultPressColors();
  HcdWs2812::begin(
      HcdConfig::FEEDBACK_WS2812_PIN, HcdConfig::FEEDBACK_WS2812_DEFAULT_COUNT);
  pcConnected = false;
  connectFlashPhase = 0;
  connectFlashPending = false;
  feedbackPixelsDirty = true;
  updateFeedbackPixels();
  updateConnectionGate();
}

void update() {
  updateConnectFlash();
  updateConnectionGate();
  updateFeedbackPixels();
}

void setPcConnected(bool connected) {
  if (connected && !pcConnected) {
    connectFlashPending = true;
    connectFlashArmedAt = millis();
    connectFlashPhase = 0;
    feedbackPixelsDirty = true;
  } else if (!connected) {
    connectFlashPending = false;
    connectFlashPhase = 0;
    feedbackPixelsDirty = true;
  }
  pcConnected = connected;
  updateConnectionGate();
  updateFeedbackPixels();
}

void setKeyPressed(uint8_t keyIndex, bool pressed) {
  if (keyIndex >= HcdConfig::KEY_COUNT) {
    return;
  }
  const uint8_t value = pressed ? 1 : 0;
  if (keyPressed[keyIndex] == value) {
    return;
  }
  keyPressed[keyIndex] = value;
  feedbackPixelsDirty = true;
  updateFeedbackPixels();
}

void setFeedbackHoldMs(uint16_t durationMs) {
  feedbackHoldMs = durationMs > HcdConfig::MAX_FEEDBACK_HOLD_MS
                       ? HcdConfig::MAX_FEEDBACK_HOLD_MS
                       : durationMs;
}

void setConnectionBrightness(uint8_t percentage) {
  connectionDuty = static_cast<uint8_t>(
      (static_cast<uint16_t>(min(percentage, static_cast<uint8_t>(100))) * 255U) /
      100U);
  updateConnectionGate();
}

void setFeedbackBrightness(uint8_t percentage) {
  feedbackDuty = static_cast<uint8_t>(
      (static_cast<uint16_t>(min(percentage, static_cast<uint8_t>(100))) * 255U) /
      100U);
  feedbackPixelsDirty = true;
  updateFeedbackPixels();
}

void setRgbConfig(
    bool nightOn,
    uint8_t nightR,
    uint8_t nightG,
    uint8_t nightB,
    bool dayOn,
    uint8_t dayR,
    uint8_t dayG,
    uint8_t dayB,
    uint8_t ledCount) {
  nightEnabled = nightOn;
  dayEnabled = (!nightOn) && dayOn;
  nightColor[0] = nightR;
  nightColor[1] = nightG;
  nightColor[2] = nightB;
  dayColor[0] = dayR;
  dayColor[1] = dayG;
  dayColor[2] = dayB;
  if (ledCount < 1) {
    ledCount = 1;
  } else if (ledCount > HcdConfig::FEEDBACK_WS2812_MAX_COUNT) {
    ledCount = HcdConfig::FEEDBACK_WS2812_MAX_COUNT;
  }
  if (ledCount != HcdWs2812::count()) {
    HcdWs2812::setCount(ledCount);
  }
  if (pcConnected && connectFlashPending) {
    startConnectFlash();
  } else {
    feedbackPixelsDirty = true;
    updateFeedbackPixels();
  }
}

void setKeyPressColor(uint8_t keyIndex, uint8_t red, uint8_t green, uint8_t blue) {
  if (keyIndex >= HcdConfig::KEY_COUNT) {
    return;
  }
  keyPressColor[keyIndex][0] = red;
  keyPressColor[keyIndex][1] = green;
  keyPressColor[keyIndex][2] = blue;
  feedbackPixelsDirty = true;
  updateFeedbackPixels();
}

}  // namespace HcdLeds
