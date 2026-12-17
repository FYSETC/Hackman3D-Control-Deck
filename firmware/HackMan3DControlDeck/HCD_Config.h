#pragma once

#include <Arduino.h>

namespace HcdConfig {

constexpr char PRODUCT_NAME[] = "HackMan3D Control Deck";
constexpr char MODEL_IDENTIFIER[] = "HCD-BASE";
constexpr char FIRMWARE_VERSION[] = "1.6.8";
constexpr unsigned long SERIAL_BAUD_RATE = 115200;

constexpr uint8_t KEY_COUNT = 16;

// Keys 1-9 keep the original 3x3 Pro Micro wiring (rows wired right-to-left).
// Keys 10-16 use the remaining Pro Micro pins: 14, 15, A0, A1, A2, 1, 0.
constexpr uint8_t KEY_PINS[KEY_COUNT] = {
    4, 3, 2, 7, 6, 5, 10, 9, 8, 14, 15, A0, A1, A2, 1, 0};

// Logic-level N-MOSFET gate for the red connection LED. HIGH turns it on.
constexpr uint8_t CONNECTION_MOSFET_GATE_PIN = 21;  // A3
constexpr bool MOSFET_GATE_ACTIVE_HIGH = true;
constexpr unsigned long LED_PWM_PERIOD_US = 2000;

// Key-feedback WS2812B chain on Pro Micro pin 16 (MOSI / PB2).
constexpr uint8_t FEEDBACK_WS2812_PIN = 16;
constexpr uint8_t FEEDBACK_WS2812_MAX_COUNT = 16;
constexpr uint8_t FEEDBACK_WS2812_DEFAULT_COUNT = 16;

constexpr unsigned long DEBOUNCE_MS = 20;
constexpr unsigned long HEARTBEAT_TIMEOUT_MS = 3000;
constexpr uint16_t DEFAULT_FEEDBACK_HOLD_MS = 120;
constexpr uint16_t MAX_FEEDBACK_HOLD_MS = 2000;
constexpr uint8_t SERIAL_LINE_LENGTH = 96;

// Triple-flash the selected day/night color when the desktop app connects.
constexpr uint16_t CONNECT_FLASH_ON_MS = 90;
constexpr uint16_t CONNECT_FLASH_OFF_MS = 90;
constexpr uint16_t CONNECT_FLASH_RGB_WAIT_MS = 400;

}  // namespace HcdConfig
