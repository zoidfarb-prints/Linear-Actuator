// =============================================================================
// LimitSwitchDistance.cpp
// =============================================================================

#include "LimitSwitchDistance.h"

#ifdef FEEDBACK_LIMIT_DISTANCE

const float LimitSwitchDistance::_stopDistances[NUM_STOPS + 1] = STOP_DISTANCES_MM;

LimitSwitchDistance::LimitSwitchDistance()
    : _motor(nullptr), _homed(false), _backingOff(false)
{}

bool LimitSwitchDistance::begin(MotorDriver* motor) {
    _motor = motor;

    // NC switches: wire between pin and GND
    // Pin reads HIGH normally, LOW when switch opens (triggered)
    pinMode(PIN_ENDSTOP_HOME, INPUT_PULLUP);
    pinMode(PIN_ENDSTOP_MAX, INPUT_PULLUP);

    DEBUG_PRINTLN(F("LimitSwitchDistance initialized."));
    return true;
}

bool LimitSwitchDistance::updateHoming() {
    if (_homed) return true;

    if (_backingOff) {
        // Wait for backoff move to complete
        if (!_motor->isMoving()) {
            _motor->setHome();
            _homed = true;
            _backingOff = false;
            DEBUG_PRINTLN(F("Homing complete (limit switch + distance)."));
            return true;
        }
        return false;
    }

    // Driving toward home — stop when endstop triggered
    if (readHomeSwitch()) {
        _motor->stop();
        delay(20);

        // Back off so switch is no longer triggered
        long backoffTarget = HOME_BACKOFF_STEPS * (-HOME_DIRECTION);
        _motor->moveTo(backoffTarget);
        _backingOff = true;

        DEBUG_PRINTLN(F("Home endstop hit, backing off..."));
    }

    return false;
}

bool LimitSwitchDistance::updateMoving(int /*targetStop*/) {
    // Stop if max endstop triggered during normal motion (safety)
    if (readMaxSwitch()) {
        _motor->stop();
        DEBUG_PRINTLN(F("Max endstop triggered during motion — stopped."));
        return true; // treat as "arrived" to prevent re-trigger loop
    }

    // Motion complete when stepper reaches target
    return !_motor->isMoving();
}

long LimitSwitchDistance::stepsForStop(int stopIndex) {
    return mmToSteps(_stopDistances[stopIndex]);
}

bool LimitSwitchDistance::isHomeTriggered() {
    return readHomeSwitch();
}

bool LimitSwitchDistance::isMaxTriggered() {
    return readMaxSwitch();
}

bool LimitSwitchDistance::isHomed() {
    return _homed;
}

bool LimitSwitchDistance::readHomeSwitch() {
    // NC switch: LOW = triggered (switch opened)
    return digitalRead(PIN_ENDSTOP_HOME) == LOW;
}

bool LimitSwitchDistance::readMaxSwitch() {
    return digitalRead(PIN_ENDSTOP_MAX) == LOW;
}

long LimitSwitchDistance::mmToSteps(float mm) {
    float stepsPerMM = (float)(STEPS_PER_REV * MICROSTEPS) /
                       ((float)PINION_TEETH * RACK_PITCH_MM);
    return (long)(mm * stepsPerMM);
}

#endif // FEEDBACK_LIMIT_DISTANCE
