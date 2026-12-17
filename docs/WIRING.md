# Pro Micro wiring

![HackMan3D Control Deck V1 wiring diagram](images/HCD_Wiring_Diagram_V1.svg)

The diagram above is validated against `HCD_Config.h` from firmware 1.7.1 for
the MOSFET wiring. Firmware 1.8.0 keeps the red connection LED on A3 and drives
key feedback from two WS2812B on Pro Micro pin 16 (MOSI / PB2).
The original draft used sequential key numbers; the firmware deliberately
reverses each physical row so the front-panel numbering matches the 3 × 3
software preview.

## Bill of materials

### Electronics

| Quantity | Component | Specification |
| ---: | --- | --- |
| 1 | Arduino Pro Micro USB-C | ATmega32U4, 5 V / 16 MHz |
| 9 | Mechanical switches | Cherry MX or compatible |
| 1 | N-channel MOSFET | IRLB8721, TO-220 (connection LED) |
| 1 | Red connection LED | 5 mm |
| 2 | WS2812B addressable LEDs | 5 V, data in series from pin 16 |
| 3 | Resistors | 100 Ω: one MOSFET gate resistor and two in series for the red LED; plus ~330 Ω optional series on WS2812 data |
| 1 | USB-C cable | Must support both data and power |
| As required | Hook-up wire and heat-shrink tubing | For wiring and insulation |

The red LED uses two 100 Ω resistors in series, for a total of 200 Ω. The two
WS2812B share +5 V and GND with the Pro Micro; DIN of the first LED connects to
pin 16 (optionally through ~330 Ω). The nine switches do not need external
resistors because the firmware enables the Pro Micro's internal pull-ups. No
MOSFET gate pull-down resistor is used in the validated HCD-BASE assembly.

### Printed parts and hardware

| Quantity | Part | Use |
| ---: | --- | --- |
| 1 | HCD-BASE enclosure set | Main printed enclosure |
| 1 | Front white-light cover | Print in **white or transparent/translucent filament** |
| 9 | MX keycaps | Cherry MX compatible |
| 4 | M2 × 10 screws | Feet |
| 4 | M3 × 8 screws | Arduino and MOSFET supports |
| 2 | M2 × 4 screws | Front white-light cover |
| 3 | M2 × 10 screws | Cherry MX switch support |

This requires **7 M2 × 10 screws in total**. The red connection LED is installed
without a separate diffuser or cover.

## Pin mapping

All switch inputs use the ATmega32U4 internal pull-ups. Connect each switch
between its assigned pin and GND.

| Front-panel control | Pro Micro pin |
| --- | --- |
| Key 1 | D4 |
| Key 2 | D3 |
| Key 3 | D2 |
| Key 4 | D7 |
| Key 5 | D6 |
| Key 6 | D5 |
| Key 7 | D10 |
| Key 8 | D9 |
| Key 9 | D8 |
| Key 10 | D14 (MISO) |
| Key 11 | D15 (SCLK) |
| Key 12 | A0 (D18) |
| Key 13 | A1 (D19) |
| Key 14 | A2 (D20) |
| Key 15 | D1 (TX) |
| Key 16 | D0 (RX) |
| Connection MOSFET gate | 21 (A3) |
| Key-feedback WS2812B data (up to 16 LEDs) | 16 (MOSI / PB2) |

Pins 1 (TX), 14, 15, 18, 19 and 20 are unused in firmware 1.8.0 and reserved
for future expansion.

The red connection LED is switched on the low side by a logic-level N-channel
MOSFET. The validated connection-LED wiring is:

1. Connect A3 to the MOSFET gate through a 100 Ω resistor.
2. Connect the MOSFET source to GND.
3. Connect the LED anode to +5 V and its cathode through two series 100 Ω
   resistors (200 Ω total) to the MOSFET drain.

The key-feedback path is a two-LED WS2812B chain:

1. Connect pin 16 to DIN of the first WS2812B (optional ~330 Ω series resistor).
2. Connect DOUT of the first LED to DIN of the second LED.
3. Tie both LED +5 V and GND to the Pro Micro supply; share a common ground.

Use a MOSFET that switches fully from a 5 V logic signal for the connection LED.
The connection MOSFET gate is active-high. Pin 0 remains unused. Native USB
serial on the Pro Micro does not consume pins 0 and 1.

The connection channel turns on after the desktop app sends `HCD_PING`. It turns
off if no heartbeat is received for three seconds. WS2812B pixels map 1:1 to
keys (configurable count 1–16, default 16 in the app RGB tab). Idle color comes from night
or day mode when enabled; otherwise idle pixels stay off. Each key uses its own
press color while held. The connection LED still requires the app heartbeat.
