#include "HCD_Ws2812.h"

#include <avr/interrupt.h>
#include <avr/io.h>

#include "HCD_Config.h"

namespace {

constexpr uint8_t MAX_LEDS = HcdConfig::FEEDBACK_WS2812_MAX_COUNT;
constexpr uint16_t RESET_DELAY_US = 300;

uint8_t ledCount = 0;
// Reserve one trailing guard byte for the final post-increment load in sendFrame().
uint8_t pixels[MAX_LEDS * 3 + 1];
volatile uint8_t* dataPort = nullptr;
uint8_t dataMask = 0;

#if F_CPU != 16000000L
#error "HCD_Ws2812 bit timing is calibrated for 16 MHz ATmega32U4 only."
#endif

// Exact 16 MHz / 800 kHz path from Adafruit_NeoPixel.
void sendFrame() {
  if (ledCount == 0 || dataPort == nullptr) {
    return;
  }

  volatile uint16_t i = static_cast<uint16_t>(ledCount) * 3U;
  volatile uint8_t* port = dataPort;
  volatile uint8_t* ptr = pixels;
  volatile uint8_t b = *ptr++;
  volatile uint8_t next;
  volatile uint8_t bit;

  const uint8_t hi = *port | dataMask;
  const uint8_t lo = *port & static_cast<uint8_t>(~dataMask);
  next = lo;
  bit = 8;

  // 20 inst. clocks per bit: HHHHHxxxxxxxxLLLLLLL
  // ST instructions:          ^   ^       ^       (T=0,5,13)
  const uint8_t oldSreg = SREG;
  cli();
  asm volatile(
      "head20%=:\n\t"
      "st   %a[port], %[hi]\n\t"
      "sbrc %[byte], 7\n\t"
      "mov  %[next], %[hi]\n\t"
      "dec  %[bit]\n\t"
      "st   %a[port], %[next]\n\t"
      "mov  %[next], %[lo]\n\t"
      "breq nextbyte20%=\n\t"
      "rol  %[byte]\n\t"
      "rjmp .+0\n\t"
      "nop\n\t"
      "st   %a[port], %[lo]\n\t"
      "nop\n\t"
      "rjmp .+0\n\t"
      "rjmp head20%=\n\t"
      "nextbyte20%=:\n\t"
      "ldi  %[bit], 8\n\t"
      "ld   %[byte], %a[ptr]+\n\t"
      "st   %a[port], %[lo]\n\t"
      "nop\n\t"
      "sbiw %[count], 1\n\t"
      "brne head20%=\n\t"
      : [port] "+e"(port),
        [ptr] "+e"(ptr),
        [byte] "+r"(b),
        [bit] "+d"(bit),
        [next] "+r"(next),
        [count] "+w"(i)
      : [hi] "r"(hi), [lo] "r"(lo)
      : "memory");
  SREG = oldSreg;

  *dataPort = lo;
  delayMicroseconds(RESET_DELAY_US);
}

}  // namespace

namespace HcdWs2812 {

void begin(uint8_t pin, uint8_t count) {
  dataPort = portOutputRegister(digitalPinToPort(pin));
  dataMask = digitalPinToBitMask(pin);
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  setCount(count);
  show();
  delayMicroseconds(RESET_DELAY_US);
  show();
}

void setCount(uint8_t count) {
  ledCount = count > MAX_LEDS ? MAX_LEDS : count;
  clear();
}

uint8_t count() { return ledCount; }

void clear() {
  for (uint8_t index = 0; index < static_cast<uint8_t>(ledCount * 3); ++index) {
    pixels[index] = 0;
  }
}

void setPixel(uint8_t index, uint8_t red, uint8_t green, uint8_t blue) {
  if (index >= ledCount) {
    return;
  }
  const uint8_t offset = static_cast<uint8_t>(index * 3);
  pixels[offset] = green;
  pixels[offset + 1] = red;
  pixels[offset + 2] = blue;
}

void show() { sendFrame(); }

}  // namespace HcdWs2812
