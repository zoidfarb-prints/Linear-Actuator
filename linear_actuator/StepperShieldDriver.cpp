// =============================================================================
// StepperShieldDriver.cpp
// =============================================================================

#include "StepperShieldDriver.h"

#ifdef MOTOR_STEPPER_SHIELD

StepperShieldDriver* StepperShieldDriver::_instance = nullptr;

StepperShieldDriver::StepperShieldDriver()
    : _shield(Adafruit_MotorShield()),
      _motor(nullptr),
      _stepper(nullptr),
      _homing(false),
      _enabled(false)
{
    _instance = this;
}

bool StepperShieldDriver::begin() {
    if (!_shield.begin()) {
        DEBUG_PRINTLN(F("Motor Shield not found! Check I2C wiring."));
        return false;
    }

    _motor = _shield.getStepper(STEPS_PER_REV, SHIELD_STEPPER_PORT);
    _motor->setSpeed(60); // RPM — AccelStepper controls actual speed

    // AccelStepper with external step functions for shield compatibility
    _stepper = new AccelStepper(stepForward, stepBackward);
    _stepper->setMaxSpeed(MAX_SPEED_STEPS_PER_SEC);
    _stepper->setAcceleration(ACCELERATION_STEPS_PER_SEC2);

    _enabled = true;
    DEBUG_PRINTLN(F("StepperShieldDriver initialized."));
    return true;
}

void StepperShieldDriver::startHoming() {
    _homing = true;
    long homingTarget = HOME_DIRECTION * 100000L; // large distance toward home
    _stepper->setSpeed(HOMING_SPEED_STEPS_PER_SEC * HOME_DIRECTION);
    DEBUG_PRINTLN(F("Homing started (stepper shield)."));
}

void StepperShieldDriver::moveTo(long targetSteps) {
    _homing = false;
    _stepper->moveTo(targetSteps);
    DEBUG_PRINT(F("Moving to step: "));
    DEBUG_PRINTLN(targetSteps);
}

void StepperShieldDriver::stop() {
    _stepper->stop();
    _homing = false;
}

void StepperShieldDriver::update() {
    if (!_enabled) return;

    if (_homing) {
        // runSpeed() moves at constant speed without target — stopped by feedback
        _stepper->runSpeed();
    } else {
        _stepper->run();
    }
}

bool StepperShieldDriver::isMoving() {
    return (_homing || _stepper->distanceToGo() != 0);
}

long StepperShieldDriver::getPosition() {
    return _stepper->currentPosition();
}

void StepperShieldDriver::setHome() {
    _stepper->setCurrentPosition(0);
    _homing = false;
    DEBUG_PRINTLN(F("Home position set."));
}

void StepperShieldDriver::enable(bool on) {
    _enabled = on;
    if (!on) {
        _stepper->disableOutputs();
        _motor->release();
    } else {
        _stepper->enableOutputs();
    }
}

// Static callbacks for AccelStepper
void StepperShieldDriver::stepForward() {
    if (_instance && _instance->_motor) {
        _instance->_motor->onestep(FORWARD, MICROSTEP);
    }
}

void StepperShieldDriver::stepBackward() {
    if (_instance && _instance->_motor) {
        _instance->_motor->onestep(BACKWARD, MICROSTEP);
    }
}

#endif // MOTOR_STEPPER_SHIELD
