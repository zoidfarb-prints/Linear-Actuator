// =============================================================================
// linear_actuator.ino — Main sketch
//
// Configuration is entirely in config.h — select motor, feedback, and control
// types there before compiling.
//
// Required libraries (install via Arduino Library Manager):
//   - AccelStepper (by Mike McCauley)
//   - Adafruit Motor Shield V2 Library (for MOTOR_STEPPER_SHIELD / MOTOR_DC_SHIELD)
//   - TMCStepper (by teemuatlut, for MOTOR_STEPPER_TMC2209)
//
// State machine:
//   STARTUP → HOMING → IDLE → MOVING → AT_STOP
//                                  ↑___________|
// =============================================================================

#include "config.h"
#include "MotorDriver.h"
#include "FeedbackSystem.h"
#include "ControlInput.h"
#include "RelayOutput.h"

// -- Motor driver --
#ifdef MOTOR_STEPPER_SHIELD
  #include "StepperShieldDriver.h"
  StepperShieldDriver motor;
#elif defined(MOTOR_STEPPER_TMC2209)
  #include "StepperTMC2209Driver.h"
  StepperTMC2209Driver motor;
#elif defined(MOTOR_SERVO)
  #include "ServoDriver.h"
  ServoDriver motor;
#elif defined(MOTOR_DC_SHIELD)
  #include "DCMotorDriver.h"
  DCMotorDriver motor;
#else
  #error "No motor type defined in config.h"
#endif

// -- Feedback system --
#ifdef FEEDBACK_SENSORLESS
  #include "SensorlessHoming.h"
  SensorlessHoming feedback;
#elif defined(FEEDBACK_LIMIT_DISTANCE)
  #include "LimitSwitchDistance.h"
  LimitSwitchDistance feedback;
#elif defined(FEEDBACK_LIMIT_DETENT)
  #include "LimitSwitchDetent.h"
  LimitSwitchDetent feedback;
#else
  #error "No feedback type defined in config.h"
#endif

// -- Control input --
#ifdef CONTROL_ROTARY
  #include "RotaryControl.h"
  RotaryControl control;
#elif defined(CONTROL_SMART_OUTLET)
  #include "SmartOutletControl.h"
  SmartOutletControl control;
#elif defined(CONTROL_APP)
  #include "AppControl.h"
  AppControl control;
#else
  #error "No control type defined in config.h"
#endif

// -- Relay output --
RelayOutput relay;

// =============================================================================
// State machine
// =============================================================================
enum State {
    STATE_STARTUP,
    STATE_HOMING,
    STATE_IDLE,
    STATE_MOVING,
    STATE_AT_STOP,
    STATE_DISABLED,
    STATE_ERROR
};

State currentState = STATE_STARTUP;
int   currentStop  = -1;
int   targetStop   = 0;

// =============================================================================
// setup()
// =============================================================================
void setup() {
    Serial.begin(SERIAL_BAUD);
    DEBUG_PRINTLN(F("=== Linear Actuator ==="));

    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);

    // Initialize subsystems
    bool ok = true;
    ok &= motor.begin();
    ok &= feedback.begin(&motor);
    ok &= control.begin();
    ok &= relay.begin();

    if (!ok) {
        DEBUG_PRINTLN(F("INIT FAILED — check wiring and config.h"));
        currentState = STATE_ERROR;
        return;
    }

    DEBUG_PRINTLN(F("Init OK. Starting homing sequence..."));
    currentState = STATE_HOMING;
    motor.startHoming();
}

// =============================================================================
// loop()
// =============================================================================
void loop() {
    motor.update();

    switch (currentState) {

        // ------------------------------------------------------------------
        case STATE_STARTUP:
            // Should not reach here; handled in setup()
            break;

        // ------------------------------------------------------------------
        case STATE_HOMING:
            digitalWrite(PIN_LED, (millis() / 250) % 2); // blink during homing

            if (feedback.updateHoming()) {
                currentStop = 0;
                DEBUG_PRINTLN(F("Homed. Entering IDLE."));
                currentState = STATE_IDLE;
                digitalWrite(PIN_LED, LOW);
            }
            break;

        // ------------------------------------------------------------------
        case STATE_IDLE: {
            bool enabled = control.isEnabled();
            int requested = control.readRequestedStop();

            if (!enabled) {
                relay.update(false, false);
                // Optionally drive to home when disabled
                if (currentStop != 0) {
                    targetStop = 0;
                    issueMove(0);
                }
                break;
            }

            if (requested != currentStop && requested >= 0) {
                targetStop = requested;
                issueMove(targetStop);
            } else {
                relay.update(currentStop > 0, enabled);
            }
            break;
        }

        // ------------------------------------------------------------------
        case STATE_MOVING:
            relay.forceOff(); // relay stays off while moving

            if (feedback.updateMoving(targetStop)) {
                currentStop = targetStop;
                DEBUG_PRINT(F("Arrived at stop "));
                DEBUG_PRINTLN(currentStop);
                currentState = (currentStop == 0) ? STATE_IDLE : STATE_AT_STOP;
            }

            // Safety: re-check endstops during motion
            if (feedback.isMaxTriggered()) {
                motor.stop();
                DEBUG_PRINTLN(F("MAX endstop hit — emergency stop."));
                currentState = STATE_ERROR;
            }
            break;

        // ------------------------------------------------------------------
        case STATE_AT_STOP: {
            bool enabled = control.isEnabled();
            int requested = control.readRequestedStop();

            relay.update(true, enabled);

            if (!enabled) {
                relay.update(false, false);
                targetStop = 0;
                issueMove(0);
                break;
            }

            if (requested != currentStop && requested >= 0) {
                targetStop = requested;
                issueMove(targetStop);
            }
            break;
        }

        // ------------------------------------------------------------------
        case STATE_DISABLED:
            relay.forceOff();
            break;

        // ------------------------------------------------------------------
        case STATE_ERROR:
            relay.forceOff();
            motor.stop();
            motor.enable(false);
            // Blink rapidly
            digitalWrite(PIN_LED, (millis() / 100) % 2);
            // TODO: add a reset mechanism (e.g., toggle switch off then on re-homes)
            break;
    }

    relay.update(
        currentState == STATE_AT_STOP,
        control.isEnabled()
    );
}

// =============================================================================
// issueMove() — compute target and command motor
// =============================================================================
void issueMove(int stop) {
    DEBUG_PRINT(F("Moving to stop "));
    DEBUG_PRINTLN(stop);

    long steps = feedback.stepsForStop(stop);

    // For servo/DC in detent mode, motor just needs a direction signal —
    // the feedback system stops it. Determine direction vs current position.
#if defined(MOTOR_SERVO) || defined(MOTOR_DC_SHIELD)
    if (stop > currentStop) {
        motor.moveTo(1);  // forward signal; feedback stops at detent
    } else if (stop < currentStop) {
        motor.moveTo(-1); // reverse signal
    } else {
        return; // already there
    }
#else
    motor.moveTo(steps);
#endif

    currentState = STATE_MOVING;
}
