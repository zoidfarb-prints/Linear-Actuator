// =============================================================================
// SensorlessHoming.cpp
// =============================================================================

#include "SensorlessHoming.h"

#if defined(MOTOR_STEPPER_TMC2209) && defined(FEEDBACK_SENSORLESS)

const float SensorlessHoming::_stopDistances[NUM_STOPS + 1] = STOP_DISTANCES_MM;

SensorlessHoming::SensorlessHoming()
    : _motor(nullptr), _homed(false), _stallDetected(false), _homingStartMs(0)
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
    }

    // Wait for motor to reach homing speed before checking stall
    if (millis() - _homingStartMs < STALL_GUARD_SETTLE_MS) {
        return false;
    }

    // Check StallGuard via TMC2209 UART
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
    return mmToSteps(_stopDistances[stopIndex]);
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

long SensorlessHoming::mmToSteps(float mm) {
    float stepsPerMM = (float)(STEPS_PER_REV * MICROSTEPS) /
                       ((float)PINION_TEETH * RACK_PITCH_MM);
    return (long)(mm * stepsPerMM);
}

#endif // TMC2209 + SENSORLESS
