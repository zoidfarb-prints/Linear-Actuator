// =============================================================================
// RotaryControl.cpp
//
// Resistor ladder wiring for SP8T rotary switch (8 positions, common to GND):
//
//   Position 0 (Disabled/Home): pin connects through 0Ω   to A0 → ~0V    → ADC ~0
//   Position 1: 1kΩ resistor divider                       → ~0.6V  → ADC ~123
//   Position 2: 2kΩ                                        → ~1.1V  → ADC ~225
//   Position 3: 3kΩ                                        → ~1.5V  → ADC ~307
//   Position 4: 4kΩ                                        → ~2.0V  → ADC ~410
//   Position 5: 5kΩ                                        → ~2.4V  → ADC ~491
//   Position 6: 6kΩ                                        → ~2.7V  → ADC ~553
//   Position 7: 7kΩ                                        → ~3.1V  → ADC ~634
//
//   Pull-up resistor (10kΩ) from A0 to 5V; each switch position routes A0 to
//   GND via the ladder resistor.
//   ADC thresholds below are midpoints between expected values.
//   See WIRING.md for the full schematic.
// =============================================================================

#include "RotaryControl.h"

#ifdef CONTROL_ROTARY

// ADC midpoint thresholds between positions (0-1023 scale, 5V reference)
// Adjust if your resistors are non-ideal — use Serial to print raw analogRead
// and set thresholds midway between observed values for each position.
static const int ROTARY_THRESHOLDS[8] = {
    62,   // midpoint between pos 0 (~0) and pos 1 (~123)
    174,  // midpoint between pos 1 (~123) and pos 2 (~225)
    266,  // midpoint between pos 2 (~225) and pos 3 (~307)
    358,  // midpoint between pos 3 (~307) and pos 4 (~410)
    450,  // midpoint between pos 4 (~410) and pos 5 (~491)
    522,  // midpoint between pos 5 (~491) and pos 6 (~553)
    594,  // midpoint between pos 6 (~553) and pos 7 (~634)
    1024  // sentinel: anything above pos 7 (~634)
};

RotaryControl::RotaryControl()
    : _lastStop(0), _lastEnabled(false)
{}

bool RotaryControl::begin() {
    // Analog pin: no pinMode needed (INPUT by default)
    // Toggle switch: active-low (NC to GND when ON)
    pinMode(PIN_TOGGLE, INPUT_PULLUP);

    DEBUG_PRINTLN(F("RotaryControl initialized."));
    DEBUG_PRINTLN(F("Tip: print analogRead(A0) to calibrate rotary thresholds."));
    return true;
}

int RotaryControl::readRequestedStop() {
    _lastStop = readRotarySwitch();
    return _lastStop;
}

bool RotaryControl::isEnabled() {
    _lastEnabled = readToggleSwitch();
    return _lastEnabled;
}

int RotaryControl::readRotarySwitch() {
    int raw = analogRead(PIN_ROTARY);

    for (int i = 0; i < 8; i++) {
        if (raw < ROTARY_THRESHOLDS[i]) {
            return i; // 0 = home/disabled, 1-7 = stops
        }
    }
    return 0; // fallback
}

bool RotaryControl::readToggleSwitch() {
    // NC toggle: LOW = enabled (switch closed), HIGH = disabled (open)
    return digitalRead(PIN_TOGGLE) == LOW;
}

#endif // CONTROL_ROTARY
