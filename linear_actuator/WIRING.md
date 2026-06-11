# Wiring Reference — Linear Actuator

All diagrams assume 5V Arduino logic. NC = Normally Closed (opens when triggered).
Adjust pin numbers in `config.h` to match your build.

---

## 1. Rotary Switch — Resistor Ladder (shared by all configurations)

The SP8T rotary switch common goes to GND. Each position connects A0 to GND
through a different resistor. A 10kΩ pull-up from A0 to 5V completes the divider.

```
5V ──────────── 10kΩ ──────────── A0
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

**Expected ADC readings (0–1023):**

| Position | Resistance | Voltage | ADC (~) |
|----------|-----------|---------|---------|
| 0 (Home) | 0Ω        | 0.00V   | 0       |
| 1        | 1kΩ       | 0.45V   | 92      |
| 2        | 2kΩ       | 0.83V   | 170     |
| 3        | 3kΩ       | 1.15V   | 236     |
| 4        | 4kΩ       | 1.43V   | 293     |
| 5        | 5kΩ       | 1.67V   | 341     |
| 6        | 6kΩ       | 1.88V   | 384     |
| 7        | 7kΩ       | 2.06V   | 422     |

> **Calibration tip:** Open the Serial Monitor, print `analogRead(A0)` each loop,
> rotate the switch through all positions, and update `ROTARY_THRESHOLDS[]` in
> `RotaryControl.cpp` to midpoints between your observed values.

---

## 2. Toggle Switch

```
Arduino Pin 2 ──── [Toggle SW] ──── GND
Arduino Pin 2 ──── 10kΩ ──────── 5V   (or use INPUT_PULLUP, omit resistor)
```
Switch closed = LOW = system enabled.

---

## 3. Motor Wiring

### 3a. Adafruit Motor Shield V2 (Stepper — Port 1 = M1+M2)

```
Arduino Mega/Nano
  SDA ──── Motor Shield SDA
  SCL ──── Motor Shield SCL
  5V  ──── Motor Shield 5V
  GND ──── Motor Shield GND

Motor Shield:
  M1+ ──── Stepper coil A+
  M1- ──── Stepper coil A-
  M2+ ──── Stepper coil B+
  M2- ──── Stepper coil B-

Separate power jack on shield: connect 12V DC supply (separate from Arduino 5V).
```

I2C address: default 0x60. Stack multiple shields with address solder jumpers.

### 3b. TMC2209 (Standalone Stepper Driver)

```
Arduino Mega                  TMC2209 Board
  D3  (STEP) ────────────── STEP
  D4  (DIR)  ────────────── DIR
  D5  (EN)   ────────────── EN     (active LOW; also pull-down 10kΩ to GND)
  TX1 (pin18)─── 1kΩ ──┬── PDN_UART
  RX1 (pin19)────────────┘         (single wire half-duplex UART)
  GND        ────────────── GND
  (no 5V from Arduino — use separate motor supply)

Motor power supply (e.g., 12–24V):
  V+ ──── VM pin on TMC2209
  GND ─── GND (common with Arduino GND)

Stepper motor:
  Coil A+ ── A1 pin
  Coil A- ── A2 pin
  Coil B+ ── B1 pin
  Coil B- ── B2 pin
```

**Arduino Nano — SoftwareSerial alternative:**
In `StepperTMC2209Driver.cpp`, uncomment the SoftwareSerial lines:
```cpp
#include <SoftwareSerial.h>
SoftwareSerial tmc_serial(10, 11); // RX=D10, TX=D11
// Then replace Serial1 with tmc_serial in the constructor
```
Wire D11 through 1kΩ to PDN_UART; connect D10 to same net.

### 3c. Continuous Rotation Servo

```
Arduino
  D9 (PWM) ──── Servo signal (yellow/white wire)
  5V       ──── Servo power  (red wire)   [use separate 5V if servo draws >500mA]
  GND      ──── Servo GND    (black/brown wire)
```

### 3d. DC Motor via Motor Shield

```
Motor Shield:
  M1 terminal ──── DC motor + and - leads
  Power jack   ──── 12V supply

Arduino → Motor Shield: same I2C wiring as 3a.
```

---

## 4. Feedback Wiring

### 4a. Sensorless Homing (TMC2209 only)
No additional wiring beyond the TMC2209 setup in 3b. StallGuard is read via UART.

### 4b. Limit Switches — Distance Mode (2 endstops)

```
Arduino D6 ──── [Home Endstop NC] ──── GND
Arduino D6 ──── 10kΩ ────────────── 5V   (or INPUT_PULLUP)

Arduino D7 ──── [Max Endstop NC] ──── GND
Arduino D7 ──── 10kΩ ────────────── 5V
```
NC switch: pin normally HIGH; switch triggers → pin goes LOW.
Mount home switch at the home position (leftmost/start of travel).
Mount max switch at far end of travel as a hard safety stop.

### 4c. Limit Switches — Detent Mode

Same 2 endstops as above PLUS one NC switch per stop position, traveling with
the rack and triggering against mechanical detents:

**Option A — Individual pins (Arduino Mega, pins 22–28):**
```
Arduino D22 ──── [Stop 1 NC switch] ──── GND
Arduino D23 ──── [Stop 2 NC switch] ──── GND
  ...
Arduino D28 ──── [Stop 7 NC switch] ──── GND
Each pin: 10kΩ pull-up to 5V (or use INPUT_PULLUP in code)
```

**Option B — Resistor ladder (Arduino Nano, single analog pin A1):**
```
5V ──── 10kΩ ──── A1
                   │
  Stop 1 NC ── 1.0kΩ ──┤
  Stop 2 NC ── 2.2kΩ ──┤
  Stop 3 NC ── 3.3kΩ ──┤
  Stop 4 NC ── 4.7kΩ ──┤
  Stop 5 NC ── 6.8kΩ ──┤
  Stop 6 NC ── 8.2kΩ ──┤
  Stop 7 NC ── 10kΩ ───┘
                    │
                   GND (common for all switch returns)
```
Only one switch triggers at a time, so the ADC reads the unique voltage of whichever
detent is active. Edit `readDetentPosition()` in `LimitSwitchDetent.cpp` to use
Option B and calibrate thresholds for your actual resistor values.

---

## 5. Relay Output

```
Arduino D10 ──── Relay module IN
5V          ──── Relay module VCC
GND         ──── Relay module GND

Relay COM  ──── One leg of tool/device power
Relay NO   ──── Other power supply terminal
           (NC terminal unused — connect NO for "energize = device ON")
```
For a solid-state relay (SSR): same control wiring; SSR handles AC or high-current DC.

---

## 6. Arduino Nano Pin Budget (worst-case count)

| Signal                     | Pin      | Notes                          |
|----------------------------|----------|--------------------------------|
| TMC2209 STEP               | D3       |                                |
| TMC2209 DIR                | D4       |                                |
| TMC2209 EN                 | D5       |                                |
| Home endstop               | D6       |                                |
| Max endstop                | D7       |                                |
| Toggle switch              | D2       | INT0 capable                   |
| Servo signal               | D9       | PWM                            |
| Relay                      | D10      |                                |
| TMC2209 UART TX (SoftSer)  | D11      |                                |
| TMC2209 UART RX (SoftSer)  | D12      |                                |
| Status LED                 | D13      | Onboard LED                    |
| Rotary switch (ladder)     | A0       | Analog                         |
| Detent switches (ladder)   | A1       | Analog (Option B only)         |
| I2C SDA (Motor Shield)     | A4       | Shared with detent Option A    |
| I2C SCL (Motor Shield)     | A5       | Shared with detent Option A    |

**Total digital pins used: 10 of 14 available (Nano)**
**Total analog pins used: 2 of 6 (A0, A1)**
Nano is viable for all configurations using resistor ladders for rotary + detent switches.
Use Option A (individual pins 22–28) on Mega; Option B (ladder on A1) on Nano.

---

## 7. Power Supply Recommendations

| Motor Type        | Motor Voltage | Arduino Supply | Notes                          |
|-------------------|--------------|----------------|--------------------------------|
| Stepper (shield)  | 12V, 2A      | 5V USB or VIN  | Shield has onboard 5V reg      |
| Stepper (TMC2209) | 12–24V, 2A   | 5V separate    | Do NOT power TMC2209 from Nano |
| Servo             | 5V, 1–2A     | 5V shared OK   | Use separate 5V if > 500mA    |
| DC motor (shield) | 12V, 2A      | 5V USB or VIN  | Shield has onboard 5V reg      |

Always connect Arduino GND and motor supply GND together (common ground).
