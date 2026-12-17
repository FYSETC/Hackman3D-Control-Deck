#include "HCD_Protocol.h"

#include <Arduino.h>
#include <stdlib.h>
#include <string.h>

#include "HCD_Config.h"
#include "HCD_Leds.h"

namespace {

char inputLine[HcdConfig::SERIAL_LINE_LENGTH];
uint8_t inputLength = 0;
unsigned long lastHeartbeatAt = 0;
bool pcConnected = false;

void setConnected(bool connected) {
  if (pcConnected == connected) {
    return;
  }
  pcConnected = connected;
  HcdLeds::setPcConnected(connected);
}

void sendInfo() {
  Serial.print(F("HCD_INFO|"));
  Serial.print(HcdConfig::PRODUCT_NAME);
  Serial.print('|');
  Serial.print(HcdConfig::MODEL_IDENTIFIER);
  Serial.print('|');
  Serial.print(HcdConfig::FIRMWARE_VERSION);
  Serial.print('|');
  Serial.println(HcdConfig::KEY_COUNT);
}

bool parseHexNibble(char value, uint8_t* out) {
  if (value >= '0' && value <= '9') {
    *out = static_cast<uint8_t>(value - '0');
    return true;
  }
  if (value >= 'a' && value <= 'f') {
    *out = static_cast<uint8_t>(value - 'a' + 10);
    return true;
  }
  if (value >= 'A' && value <= 'F') {
    *out = static_cast<uint8_t>(value - 'A' + 10);
    return true;
  }
  return false;
}

bool parseRgbHex(const char* text, uint8_t* red, uint8_t* green, uint8_t* blue) {
  if (text == nullptr || strlen(text) != 6) {
    return false;
  }
  uint8_t nibbles[6];
  for (uint8_t index = 0; index < 6; ++index) {
    if (!parseHexNibble(text[index], &nibbles[index])) {
      return false;
    }
  }
  *red = static_cast<uint8_t>((nibbles[0] << 4) | nibbles[1]);
  *green = static_cast<uint8_t>((nibbles[2] << 4) | nibbles[3]);
  *blue = static_cast<uint8_t>((nibbles[4] << 4) | nibbles[5]);
  return true;
}

// Split the next '|' field in-place. Returns nullptr at end of string.
char* nextField(char** cursor) {
  if (cursor == nullptr || *cursor == nullptr || **cursor == '\0') {
    return nullptr;
  }
  char* start = *cursor;
  char* split = strchr(start, '|');
  if (split == nullptr) {
    *cursor = start + strlen(start);
    return start;
  }
  *split = '\0';
  *cursor = split + 1;
  return start;
}

void handleLine(const char* line) {
  if (strcmp(line, "HCD_PING") == 0) {
    lastHeartbeatAt = millis();
    setConnected(true);
    Serial.println(F("HCD_PONG"));
    return;
  }

  if (strcmp(line, "HCD_GET_INFO") == 0) {
    sendInfo();
    return;
  }

  constexpr char LED_HOLD_PREFIX[] = "HCD_SET_LED_HOLD|";
  if (strncmp(line, LED_HOLD_PREFIX, sizeof(LED_HOLD_PREFIX) - 1) == 0) {
    const unsigned long requested = strtoul(
        line + sizeof(LED_HOLD_PREFIX) - 1, nullptr, 10);
    const uint16_t duration = requested > HcdConfig::MAX_FEEDBACK_HOLD_MS
                                  ? HcdConfig::MAX_FEEDBACK_HOLD_MS
                                  : static_cast<uint16_t>(requested);
    HcdLeds::setFeedbackHoldMs(duration);
    Serial.print(F("HCD_LED_HOLD|"));
    Serial.println(duration);
    return;
  }

  constexpr char CONNECTION_BRIGHTNESS_PREFIX[] =
      "HCD_SET_CONNECTION_BRIGHTNESS|";
  if (strncmp(
          line,
          CONNECTION_BRIGHTNESS_PREFIX,
          sizeof(CONNECTION_BRIGHTNESS_PREFIX) - 1) == 0) {
    const uint8_t percentage = static_cast<uint8_t>(min(
        strtoul(line + sizeof(CONNECTION_BRIGHTNESS_PREFIX) - 1, nullptr, 10),
        100UL));
    HcdLeds::setConnectionBrightness(percentage);
    return;
  }

  constexpr char FEEDBACK_BRIGHTNESS_PREFIX[] =
      "HCD_SET_FEEDBACK_BRIGHTNESS|";
  if (strncmp(
          line,
          FEEDBACK_BRIGHTNESS_PREFIX,
          sizeof(FEEDBACK_BRIGHTNESS_PREFIX) - 1) == 0) {
    const uint8_t percentage = static_cast<uint8_t>(min(
        strtoul(line + sizeof(FEEDBACK_BRIGHTNESS_PREFIX) - 1, nullptr, 10),
        100UL));
    HcdLeds::setFeedbackBrightness(percentage);
    return;
  }

  constexpr char RGB_CONFIG_PREFIX[] = "HCD_RGB_CONFIG|";
  if (strncmp(line, RGB_CONFIG_PREFIX, sizeof(RGB_CONFIG_PREFIX) - 1) == 0) {
    // HCD_RGB_CONFIG|<night_en>|<RRGGBB>|<day_en>|<RRGGBB>|<count>
    char payload[HcdConfig::SERIAL_LINE_LENGTH];
    strncpy(payload, line + sizeof(RGB_CONFIG_PREFIX) - 1, sizeof(payload) - 1);
    payload[sizeof(payload) - 1] = '\0';
    char* cursor = payload;
    char* nightEnToken = nextField(&cursor);
    char* nightColorToken = nextField(&cursor);
    char* dayEnToken = nextField(&cursor);
    char* dayColorToken = nextField(&cursor);
    char* countToken = nextField(&cursor);
    if (nightEnToken == nullptr || nightColorToken == nullptr ||
        dayEnToken == nullptr || dayColorToken == nullptr ||
        countToken == nullptr) {
      return;
    }
    uint8_t nightR = 0;
    uint8_t nightG = 0;
    uint8_t nightB = 0;
    uint8_t dayR = 0;
    uint8_t dayG = 0;
    uint8_t dayB = 0;
    if (!parseRgbHex(nightColorToken, &nightR, &nightG, &nightB) ||
        !parseRgbHex(dayColorToken, &dayR, &dayG, &dayB)) {
      return;
    }
    const bool nightEnabled = strtoul(nightEnToken, nullptr, 10) != 0;
    const bool dayEnabled = strtoul(dayEnToken, nullptr, 10) != 0;
    uint8_t ledCount = static_cast<uint8_t>(min(
        strtoul(countToken, nullptr, 10),
        static_cast<unsigned long>(HcdConfig::FEEDBACK_WS2812_MAX_COUNT)));
    if (ledCount == 0) {
      ledCount = 1;
    }
    HcdLeds::setRgbConfig(
        nightEnabled,
        nightR,
        nightG,
        nightB,
        dayEnabled,
        dayR,
        dayG,
        dayB,
        ledCount);
    return;
  }

  constexpr char RGB_KEY_PREFIX[] = "HCD_RGB_KEY|";
  if (strncmp(line, RGB_KEY_PREFIX, sizeof(RGB_KEY_PREFIX) - 1) == 0) {
    // HCD_RGB_KEY|<1-16>|<RRGGBB>
    char payload[HcdConfig::SERIAL_LINE_LENGTH];
    strncpy(payload, line + sizeof(RGB_KEY_PREFIX) - 1, sizeof(payload) - 1);
    payload[sizeof(payload) - 1] = '\0';
    char* cursor = payload;
    char* keyToken = nextField(&cursor);
    char* colorToken = nextField(&cursor);
    if (keyToken == nullptr || colorToken == nullptr) {
      return;
    }
    const unsigned long keyId = strtoul(keyToken, nullptr, 10);
    uint8_t red = 0;
    uint8_t green = 0;
    uint8_t blue = 0;
    if (keyId < 1 || keyId > HcdConfig::KEY_COUNT ||
        !parseRgbHex(colorToken, &red, &green, &blue)) {
      return;
    }
    HcdLeds::setKeyPressColor(
        static_cast<uint8_t>(keyId - 1), red, green, blue);
  }
}

void readSerial() {
  while (Serial.available() > 0) {
    const char character = static_cast<char>(Serial.read());
    if (character == '\r') {
      continue;
    }
    if (character == '\n') {
      inputLine[inputLength] = '\0';
      if (inputLength > 0) {
        handleLine(inputLine);
      }
      inputLength = 0;
      continue;
    }
    if (inputLength < HcdConfig::SERIAL_LINE_LENGTH - 1) {
      inputLine[inputLength++] = character;
    } else {
      inputLength = 0;
    }
  }
}

}  // namespace

namespace HcdProtocol {

void begin() {
  Serial.begin(HcdConfig::SERIAL_BAUD_RATE);
  Serial.print(F("HCD_READY|"));
  Serial.println(HcdConfig::FIRMWARE_VERSION);
}

void update() {
  readSerial();
  if (pcConnected && millis() - lastHeartbeatAt > HcdConfig::HEARTBEAT_TIMEOUT_MS) {
    setConnected(false);
  }
}

void sendKeyEvent(uint8_t keyId, bool pressed) {
  Serial.print(F("HCD_KEY|"));
  Serial.print(keyId);
  Serial.print('|');
  Serial.println(pressed ? F("DOWN") : F("UP"));
}

}  // namespace HcdProtocol
