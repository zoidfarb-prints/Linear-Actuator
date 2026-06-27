// =============================================================================
// SensorlessHoming.cpp
// =============================================================================

#include "SensorlessHoming.h"
#include "../utils/MotionMath.h"

#if defined(MOTOR_STEPPER_TMC2209) && defined(FEEDBACK_SENSORLESS)

SensorlessHoming::SensorlessHoming()
    : _motor(nullptr), _homed(false), _stallDetected(false), _homingStartMs(0), _homingStartPos(0)
{}

bool SensorlessHoming::begin(MotorDriver* motor) {
    _motor = static_cast<StepperTMC2209Driver*>(motor);
    if (!_motor) {
        DEBUG_PRINTLN(F("SensorlessHoming: invalid motor pointer"));
        return false;
    }
    DEBUG_PRINTLN(F("SensorlessHoming initialized."));
    return true;
}

bool SensorlessHoming::updateHoming() {
    if (_homed) return true;

    if (_homingStartMs == 0) {
        _homingStartMs = millis();
        _homingStartPos = _motor->getPosition();
    }

    // Force-home if motor has traveled the full rack length + margin without a stall.
    // Covers cases where SGTHRS is too low to detect the endstop.
    long traveled = abs(_motor->getPosition() - _homingStartPos);
    long maxSteps  = (long)(HOMING_MAX_TRAVEL_MM * stepsPerMM());
    if (traveled >= maxSteps) {
        _motor->stop();
        delay(50);
        long backoffTarget = HOME_BACKOFF_STEPS * (-HOME_DIRECTION);
        _motor->moveTo(backoffTarget);
        while (_motor->isMoving()) { _motor->update(); }
        _motor->setHome();
        _homed = true;
        _homingStartMs = 0;
        DEBUG_PRINTLN(F("Homing: max travel reached — position forced to home."));
        return true;
    }

    // Wait for motor to reach homing speed before checking stall
    if (millis() - _homingStartMs < STALL_GUARD_SETTLE_MS) {
        return false;
    }

    // Log DIAG pin state every 200ms during homing.
    // DIAG is open-drain active LOW: pulls to GND on stall, HIGH (via pullup) normally.
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 200) {
        lastPrint = millis();
        uint32_t drv = _motor->getDrvStatus();
        bool diag    = _motor->isStalled();
        DEBUG_PRINT(F("DRV_STATUS: 0x")); Serial.print(drv, HEX);
        DEBUG_PRINT(F("  CS_ACTUAL: ")); Serial.print((drv >> 16) & 0x1F);
        DEBUG_PRINT(F("  DIAG: ")); Serial.println(diag ? F("HIGH (stall)") : F("LOW"));
    }

    if (_motor->isStalled()) {
        _motor->stop();
        delay(50); // brief pause before backoff

        // Back off from mechanical stop
        long backoffTarget = HOME_BACKOFF_STEPS * (-HOME_DIRECTION);
        _motor->moveTo(backoffTarget);

        // Wait for backoff to complete
        while (_motor->isMoving()) {
            _motor->update();
        }

        _motor->setHome();
        _homed = true;
        _homingStartMs = 0;
        DEBUG_PRINTLN(F("Sensorless homing complete."));
        return true;
    }

    return false;
}

bool SensorlessHoming::updateMoving(int targetStop) {
    // For stepper with step-based positioning, motion is complete when AccelStepper stops
    return !_motor->isMoving();
}

long SensorlessHoming::stepsForStop(int stopIndex) {
    // Stops are measured from home in the direction away from the endstop.
    // Negate by HOME_DIRECTION so this works regardless of which end home is on.
    return ::mmToSteps(g_stopPositionsMM[stopIndex]) * (-HOME_DIRECTION);
}

bool SensorlessHoming::isHomeTriggered() {
    return _motor->isStalled(); // approximate — only valid during homing
}

bool SensorlessHoming::isMaxTriggered() {
    return false; // no dedicated max endstop in sensorless mode
}

bool SensorlessHoming::isHomed() {
    return _homed;
}

// mmToSteps() now delegated to MotionMath.h

#endif // TMC2209 + SENSORLESS
