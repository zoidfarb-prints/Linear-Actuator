// =============================================================================
// config.h — Linear Actuator Configuration
// =============================================================================
// All project settings live here. Change values to match your hardware.
// Recompile after any change.
// =============================================================================

#pragma once

// -----------------------------------------------------------------------------
// MOTOR TYPE — select exactly one
// -----------------------------------------------------------------------------
#define MOTOR_STEPPER_SHIELD   // Stepper via Adafruit Motor Shield V2 (I2C)
// #define MOTOR_STEPPER_TMC2209  // Stepper via TMC2209 (STEP/DIR + UART)
// #define MOTOR_SERVO            // Continuous rotation servo
// #define MOTOR_DC_SHIELD        // DC gear motor via Adafruit Motor Shield V2

// -----------------------------------------------------------------------------
// FEEDBACK TYPE — select exactly one
// Some combinations are invalid (see comments)
// -----------------------------------------------------------------------------
// #define FEEDBACK_SENSORLESS    // Back-EMF/StallGuard — TMC2209 + stepper ONLY
#define FEEDBACK_LIMIT_DISTANCE   // 2 endstops + rotation distance for stops
// #define FEEDBACK_LIMIT_DETENT  // 2 endstops + detent switches per stop position

// Compile-time guard: sensorless homing requires TMC2209
#if defined(FEEDBACK_SENSORLESS) && !defined(MOTOR_STEPPER_TMC2209)
  #error "FEEDBACK_SENSORLESS requires MOTOR_STEPPER_TMC2209"
#endif

// Rotation distance feedback only valid with steppers
#if defined(FEEDBACK_LIMIT_DISTANCE) && (defined(MOTOR_SERVO) || defined(MOTOR_DC_SHIELD))
  #error "FEEDBACK_LIMIT_DISTANCE (rotation distance mode) only supported with stepper motors"
#endif

// -----------------------------------------------------------------------------
// CONTROL INPUT — select exactly one
// -----------------------------------------------------------------------------
#define CONTROL_ROTARY            // 8-position rotary switch (resistor ladder)
// #define CONTROL_SMART_OUTLET   // Smart outlet priority system (stub)
// #define CONTROL_APP            // Smartphone app (stub)

// -----------------------------------------------------------------------------
// POSITION CONFIGURATION
// -----------------------------------------------------------------------------
#define NUM_STOPS         7       // Number of selectable positions (max 7)
                                  // Position 0 = disabled/home

// Names for each stop (used in serial debug output)
#define STOP_NAMES { "Home/Disabled", "Stop 1", "Stop 2", "Stop 3", \
                     "Stop 4", "Stop 5", "Stop 6", "Stop 7" }

// -----------------------------------------------------------------------------
// MOTION PARAMETERS (stepper only)
// -----------------------------------------------------------------------------
// Physical rack & pinion geometry
#define STEPS_PER_REV       200   // Motor steps per revolution (1.8° stepper)
#define MICROSTEPS          16    // Microstepping divisor (1, 2, 4, 8, 16)
#define PINION_TEETH        20    // Number of teeth on pinion gear
#define RACK_PITCH_MM       2.0   // Distance between rack teeth in mm

// Derived: steps per mm of linear travel
// (STEPS_PER_REV * MICROSTEPS) / (PINION_TEETH * RACK_PITCH_MM)
// Default: (200 * 16) / (20 * 2.0) = 80 steps/mm

// Distance from home to each stop in mm
// Index 0 = home (always 0), indices 1-7 = stop positions
#define STOP_DISTANCES_MM { 0.0f, 20.0f, 40.0f, 60.0f, 80.0f, 100.0f, 120.0f, 140.0f }

// Homing: direction to drive toward home switch
// 1 = positive direction, -1 = negative direction
#define HOME_DIRECTION      (-1)

// Speed & acceleration
#define MAX_SPEED_STEPS_PER_SEC   2000.0f
#define HOMING_SPEED_STEPS_PER_SEC 500.0f
#define ACCELERATION_STEPS_PER_SEC2 1000.0f

// After homing, back off this many steps before zeroing position
#define HOME_BACKOFF_STEPS  50

// -----------------------------------------------------------------------------
// SERVO PARAMETERS (servo only)
// -----------------------------------------------------------------------------
// Servo "speed" is set by pulse width deviation from neutral (1500 µs)
// Positive = one direction, negative = other direction
#define SERVO_FWD_SPEED     100   // µs above neutral (1500+100 = 1600 µs)
#define SERVO_REV_SPEED    (-100) // µs below neutral
#define SERVO_STOP          0     // neutral

// Time-based positioning: ms to travel between detent positions
// Used with FEEDBACK_LIMIT_DETENT when servo is selected
#define SERVO_TRAVEL_TIMEOUT_MS 5000  // abort if detent not reached in this time

// -----------------------------------------------------------------------------
// DC MOTOR PARAMETERS (DC motor only)
// -----------------------------------------------------------------------------
// Motor Shield channel: 1, 2, 3, or 4
#define DC_MOTOR_CHANNEL    1
// Speed 0-255
#define DC_FWD_SPEED        200
#define DC_REV_SPEED        200

// Time-based positioning (same timeout as servo)
#define DC_TRAVEL_TIMEOUT_MS 5000

// -----------------------------------------------------------------------------
// MOTOR SHIELD PARAMETERS (stepper via shield)
// -----------------------------------------------------------------------------
#define SHIELD_STEPPER_PORT 1     // Motor Shield stepper port: 1 or 2
                                  // Port 1 = M1+M2, Port 2 = M3+M4

// -----------------------------------------------------------------------------
// TMC2209 PARAMETERS
// -----------------------------------------------------------------------------
#define TMC2209_R_SENSE         0.11f   // Sense resistor value (Ω) — check board
#define TMC2209_CURRENT_MA      800     // Run current in mA
#define TMC2209_HOLD_CURRENT_MA 400     // Hold current (lower = less heat)

// StallGuard threshold for sensorless homing (0-255, lower = more sensitive)
#define TMC2209_STALL_THRESHOLD  10

// UART address (0-3, set via MS1/MS2 pins on TMC2209)
#define TMC2209_ADDRESS         0

// -----------------------------------------------------------------------------
// PIN ASSIGNMENTS
// Defaults target Arduino Mega. See WIRING.md for Nano-compatible pinout.
// -----------------------------------------------------------------------------

// -- TMC2209 pins --
#define PIN_TMC_STEP        3
#define PIN_TMC_DIR         4
#define PIN_TMC_EN          5   // Active LOW
// TMC2209 UART: wire PDN_UART to Serial1 RX+TX via 1kΩ resistor (Mega pin 18/19)
// On Nano: use SoftwareSerial on pins 10/11 (edit StepperTMC2209Driver.cpp)

// -- Servo pin --
#define PIN_SERVO           9   // Must be PWM-capable

// -- Endstop pins (feedback options 1 and 2) --
#define PIN_ENDSTOP_HOME    6   // Home/min limit switch — NC, pulls LOW when triggered
#define PIN_ENDSTOP_MAX     7   // Max travel limit switch — NC, pulls LOW when triggered

// -- Detent switch pins (feedback option 3, one per stop) --
// NC switches: normally LOW (closed to GND), open = HIGH when triggered
// Alternatively wire as resistor ladder on one analog pin — see WIRING.md
// Using individual pins here for clarity; combine with resistor ladder to save pins
#define PIN_DETENT_BASE     22  // Mega pins 22-28 (7 switches)
                                // For Nano: use A1-A5 as digital + resistor ladder

// -- Rotary switch pin (analog resistor ladder) --
#define PIN_ROTARY          A0

// -- Toggle switch pin --
#define PIN_TOGGLE          2   // Interrupt-capable pin preferred

// -- Relay output pin --
#define PIN_RELAY           10  // HIGH = relay energized

// -- Status LED (optional) --
#define PIN_LED             13  // Onboard LED

// -----------------------------------------------------------------------------
// RELAY OUTPUT CONFIGURATION
// -----------------------------------------------------------------------------
// Relay is ON when: system enabled (toggle) AND actuator is at a valid stop
#define RELAY_ON_DELAY_MS       0     // ms to wait after reaching stop before relay ON
#define RELAY_OFF_DELAY_MS    500     // ms to wait after leaving stop / disabling before relay OFF
#define RELAY_ACTIVE_HIGH      true   // true = HIGH energizes relay, false = LOW energizes

// -----------------------------------------------------------------------------
// SMART OUTLET CONTROL (stub — future implementation)
// -----------------------------------------------------------------------------
// Number of monitored outlets
#define SMART_OUTLET_COUNT  7
// Debounce time in ms (how long an outlet must be ON before it "wins")
#define SMART_OUTLET_DEBOUNCE_MS 500

// -----------------------------------------------------------------------------
// SERIAL DEBUG
// -----------------------------------------------------------------------------
#define SERIAL_BAUD         115200
#define DEBUG_ENABLED       true   // Set false to disable all Serial output

#if DEBUG_ENABLED
  #define DEBUG_PRINT(x)    Serial.print(x)
  #define DEBUG_PRINTLN(x)  Serial.println(x)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
#endif
