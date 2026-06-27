# Wiring Reference — Linear Actuator

**Target hardware:**
- Adafruit ESP32-S2 Feather ([#5000](https://www.adafruit.com/product/5000))
- Adafruit TMC2209 Stepper Driver Breakout ([#6121](https://www.adafruit.com/product/6121))

**All GPIO is 3.3V logic.** Do not connect 5V signals directly to Feather pins.

---

## 1. Rotary Switch — Resistor Ladder (CONTROL_ROTARY)

SP8T rotary switch, common to GND. Each position routes A0 to GND through a
different resistor. A 10kΩ pull-up from A0 to the Feather **3V3** pin completes
the divider.

```
3V3 ──── 10kΩ ──── A0
                    │
Rotary switch positions (common to GND):
  Pos 0 (Home)  ── 0Ω wire ──────┤
  Pos 1         ── 1kΩ ──────────┤
  Pos 2         ── 2kΩ ──────────┤
  Pos 3         ── 3kΩ ──────────┤
  Pos 4         ── 4kΩ ──────────┤
  Pos 5         ── 5kΩ ──────────┤
  Pos 6         ── 6kΩ ──────────┤
  Pos 7         ── 7kΩ ──────────┘
                            │
                           GND
```

**Expected ADC readings (12-bit, 0–4095, 3.3V reference):**

| Position | Resistance | Voltage | ADC (~) |
|----------|-----------|---------|---------|
| 0 (Home) | 0Ω        | 0.00V   | 0       |
| 1        | 1kΩ       | 0.30V   | 372     |
| 2        | 2kΩ       | 0.55V   | 683     |
| 3        | 3kΩ       | 0.76V   | 946     |
| 4        | 4kΩ       | 0.94V   | 1170    |
| 5        | 5kΩ       | 1.10V   | 1365    |
| 6        | 6kΩ       | 1.24V   | 1537    |
| 7        | 7kΩ       | 1.36V   | 1688    |

> **Calibrate before use.** The ESP32-S2 ADC is non-linear near 0V and 3.3V.
> Switch CONTROL_SERIAL_DEBUG temporarily, rotate through each position,
> print `analogRead(A0)` each loop, and update `ROTARY_THRESHOLDS[]` in
> `RotaryControl.cpp` to midpoints between your observed values.

---

## 2. E-Stop Button

NC momentary pushbutton. Fails safe on open circuit or broken wire.

```
Feather A3 ──── [NC E-Stop button] ──── GND
Feather A3 ──── INPUT_PULLUP (no external resistor needed)
```

| Button state       | Pin voltage | Interrupt |
|--------------------|-------------|-----------|
| Not pressed        | LOW (NC closed → pulled to GND) | — |
| Pressed or wire cut| HIGH (contacts open → pulled up) | RISING fires → STATE_ERROR |

Any Feather GPIO pin can be used — not restricted to a specific interrupt pin
as it was on AVR (all ESP32-S2 GPIOs support interrupts).

**Recovery sequence:**
1. Release the e-stop button (contacts close, pin returns LOW)
2. With physical rotary control: cycle the toggle switch OFF → ON
3. With serial debug: type `home`
4. Actuator re-homes before accepting position commands

---

### Future upgrade — cut-power e-stop

Wire the NC button in series with the motor PSU positive rail:

```
Motor PSU +12V ──── [NC E-Stop button] ──── TMC2209 VM
                              │
                         sense wire
                              │
Feather A3 ──── 10kΩ ──── Motor PSU IN  (12V divided to ~3.0V — safe for 3.3V logic)
                              │
               47kΩ ──── GND
```

Resistor divider: 10kΩ + 47kΩ scales 12V → ~9.9V × (47/57) ≈ wait, recalculate:
10kΩ / (10kΩ + 47kΩ) × 12V ≈ 2.1V. Adjust divider values as needed to stay
below 3.3V. Add a 1N4007 flyback diode across the motor supply output.

---

## 3. Toggle Switch (CONTROL_ROTARY)

```
Feather D12 ──── [Toggle SW] ──── GND
Feather D12 ──── INPUT_PULLUP
```

Switch closed = LOW = system enabled.

---

## 4. Motor — TMC2209 Wiring

### Adafruit TMC2209 Breakout (#6121)

```
Feather                      TMC2209 Board (#6121)
  D5  (STEP) ─────────────── STEP
  D6  (DIR)  ─────────────── DIR
  D9  (EN)   ─────────────── EN      (active LOW; add 10kΩ pull-down to GND)
  TX  (Serial1) ── 1kΩ ──┬── UART   (single-wire half-duplex)
  RX  (Serial1) ──────────┘
  3V3            ─────────── VDD     (3.3V logic — board supports 3.3–5V)
  GND            ─────────── GND

Motor power supply (12–24V DC, ≥2A):
  V+ ──── + terminal block on TMC2209 board
  V- ──── - terminal block (common GND with Feather)

Stepper motor:
  Coil A+ ── A1 terminal
  Coil A- ── A2 terminal
  Coil B+ ── B1 terminal
  Coil B- ── B2 terminalTh
```

**UART wiring detail:**
The Adafruit TMC2209 board exposes a single `UART` pin for half-duplex
communication. Wire the Feather's TX through a 1kΩ series resistor to this
pin, then connect RX to the same node (after the resistor). This allows the
ESP32-S2's `Serial1` hardware UART to both write config registers and read
back StallGuard status.

**Current setting:**
The board has an onboard current-limiting potentiometer. The pot sets a
hardware ceiling; the `TMC2209_CURRENT_MA` config value sets the UART software
target. Effective current = lower of the two. Set the pot first (measure with
multimeter if needed), then tune `TMC2209_CURRENT_MA`.

---

## 5. Feedback Wiring

### 5a. Sensorless (FEEDBACK_SENSORLESS) — recommended

No additional hardware — StallGuard is read via the UART connection above.
The TMC2209 detects motor stall at both physical endstops without any switches.

### 5b. Limit Switches — Distance Mode (FEEDBACK_LIMIT_DISTANCE)

Two NC endstops; step count determines stop positions.

```
Feather D10 ──── [Home Endstop NC] ──── GND  (+ INPUT_PULLUP)
Feather D11 ──── [Max Endstop NC]  ──── GND  (+ INPUT_PULLUP)
```

NC switch: pin normally HIGH; switch triggers → pin goes LOW.
Mount home switch at the start of travel (home position).
Mount max switch at far end as a hard safety limit.

### 5c. Limit Switches — Detent Mode (FEEDBACK_LIMIT_DETENT)

Same two endstops as 5b, plus one NC switch per stop position on a resistor
ladder (single analog pin A1):

```
3V3 ──── 10kΩ ──── A1
                    │
  Stop 1 NC ── 1.0kΩ ──┤
  Stop 2 NC ── 2.2kΩ ──┤
  Stop 3 NC ── 3.3kΩ ──┤
  Stop 4 NC ── 4.7kΩ ──┤
  Stop 5 NC ── 6.8kΩ ──┤
  Stop 6 NC ── 8.2kΩ ──┤
  Stop 7 NC ── 10kΩ  ──┘
                    │
                   GND (common return for all detent switches)
```

Only one switch triggers at a time; ADC reads the unique voltage of whichever
detent is engaged. Calibrate thresholds for your resistor values (same process
as the rotary switch above). Use the 3V3 pin for pull-up — not 5V.

---

## 6. Relay Output

```
Feather A4 ──── Relay module IN
Feather 3V3 ─── Relay module VCC   (only if relay module accepts 3.3V)
  OR
External 5V ─── Relay module VCC   (if relay module requires 5V coil)
GND         ─── Relay module GND

Relay COM  ──── One leg of dust collector power
Relay NO   ──── Power supply terminal
           (NO = Normally Open: relay energized → collector runs)
```

> **3.3V relay modules:** Many modern relay modules with optoisolators trigger
> reliably at 3.3V input. Verify your specific module's datasheet. If the relay
> uses a 5V coil but a 3.3V-compatible input, you can power VCC from USB/VBUS
> (5V on the Feather header) while keeping the control signal at 3.3V.

For a solid-state relay (SSR): most SSRs trigger at 3–32V input, so 3.3V
from the Feather will work directly.

---

## 7. ESP32-S2 Feather Pin Budget

| Signal                     | Feather Pin | Notes                              |
|----------------------------|-------------|------------------------------------|
| TMC2209 STEP               | D5          |                                    |
| TMC2209 DIR                | D6          |                                    |
| TMC2209 EN                 | D9          | Active LOW                         |
| Home endstop               | D10         | FEEDBACK_LIMIT_DISTANCE/_DETENT    |
| Max endstop                | D11         | FEEDBACK_LIMIT_DISTANCE/_DETENT    |
| Toggle switch              | D12         | CONTROL_ROTARY                     |
| Status LED                 | D13         | Onboard LED                        |
| E-stop button (NC)         | A3          | Interrupt-capable (any GPIO)       |
| Relay output               | A4          |                                    |
| Rotary switch (ladder)     | A0          | CONTROL_ROTARY, analog             |
| Detent switches (ladder)   | A1          | FEEDBACK_LIMIT_DETENT, analog      |
| TMC2209 UART TX            | TX (Serial1)| Hardware UART — no SoftSerial      |
| TMC2209 UART RX            | RX (Serial1)| Hardware UART                      |

**Total Feather pins used: 11** (of ~16 available GPIO)  
D5, D6, D9–D13 on one rail; A0, A1, A3, A4 on the other.  
SCL, SDA, A2, A5 remain free for future expansion (e.g., I2C display, extra sensor).

---

## 8. Power Supply

| Rail         | Source                    | Notes                                  |
|--------------|---------------------------|----------------------------------------|
| Motor 12–24V | Separate DC supply, ≥2A   | Connect to TMC2209 + and - terminals   |
| Feather 3.3V | USB or LiPo via Feather   | All GPIO logic; also powers TMC2209 VDD|
| Common GND   | Shared between all rails  | Connect Feather GND to motor supply GND|

Do **not** power the motor supply from the Feather's 3.3V or USB 5V rail.
Always common the grounds.
