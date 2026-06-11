// =============================================================================
// DCMotorDriver.cpp
// =============================================================================

#include "DCMotorDriver.h"

#ifdef MOTOR_DC_SHIELD

DCMotorDriver::DCMotorDriver()
    : _shield(Adafruit_MotorShield()),
      _motor(nullptr),
      _moving(false),
      _enabled(false),
      _currentStop(0),
      _moveStartMs(0)
{}

bool DCMotorDriver::begin() {
    if (!_shield.begin()) {
        DEBUG_PRINTLN(F("Motor Shield not found! Check I2C wiring."));
        return false;
    }

    _motor = _shield.getMotor(DC_MOTOR_CHANNEL);
    _motor->setSpeed(DC_FWD_SPEED);
    stop();

    _enabled = true;
    DEBUG_PRINTLN(F("DCMotorDriver initialized."));
    return true;
}

void DCMotorDriver::startHoming() {
    _moving = true;
    _moveStartMs = millis();
    driveReverse(); // toward home
    DEBUG_PRINTLN(F("Homing started (DC motor)."));
}

void DCMotorDriver::moveTo(long /*targetSteps*/) {
    _moving = true;
    _moveStartMs = millis();
    driveForward();
}

void DCMotorDriver::stop() {
    if (_motor) _motor->run(RELEASE);
    _moving = false;
}

void DCMotorDriver::update() {
    if (!_enabled || !_moving) return;

    if (millis() - _moveStartMs > DC_TRAVEL_TIMEOUT_MS) {
        stop();
        DEBUG_PRINTLN(F("DC motor travel timeout — stopped."));
    }
}

bool DCMotorDriver::isMoving() {
    return _moving;
}

long DCMotorDriver::getPosition() {
    return _currentStop;
}

void DCMotorDriver::setHome() {
    _currentStop = 0;
    _moving = false;
    stop();
    DEBUG_PRINTLN(F("DC motor home set."));
}

void DCMotorDriver::enable(bool on) {
    _enabled = on;
    if (!on) stop();
}

void DCMotorDriver::driveForward() {
    if (_motor) {
        _motor->setSpeed(DC_FWD_SPEED);
        _motor->run(FORWARD);
    }
}

void DCMotorDriver::driveReverse() {
    if (_motor) {
        _motor->setSpeed(DC_REV_SPEED);
        _motor->run(BACKWARD);
    }
}

#endif // MOTOR_DC_SHIELD
