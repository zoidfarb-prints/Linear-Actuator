// =============================================================================
// ServoDriver.cpp
// =============================================================================

#include "ServoDriver.h"

#ifdef MOTOR_SERVO

ServoDriver::ServoDriver()
    : _moving(false), _enabled(false), _currentStop(0), _moveStartMs(0)
{}

bool ServoDriver::begin() {
    _servo.attach(PIN_SERVO);
    stop();  // Set to neutral immediately
    _enabled = true;
    DEBUG_PRINTLN(F("ServoDriver initialized."));
    return true;
}

void ServoDriver::startHoming() {
    _moving = true;
    _moveStartMs = millis();
    driveReverse(); // Drive toward home switch
    DEBUG_PRINTLN(F("Homing started (servo)."));
}

void ServoDriver::moveTo(long /*targetSteps*/) {
    // For servo, motion direction is managed by the feedback system.
    // This stub drives forward; feedback system calls stop() when detent hit.
    _moving = true;
    _moveStartMs = millis();
    driveForward();
}

void ServoDriver::stop() {
    _servo.writeMicroseconds(1500 + SERVO_STOP);
    _moving = false;
}

void ServoDriver::update() {
    if (!_enabled || !_moving) return;

    // Timeout guard: stop if travel takes too long (detent switch missed)
    if (millis() - _moveStartMs > SERVO_TRAVEL_TIMEOUT_MS) {
        stop();
        DEBUG_PRINTLN(F("Servo travel timeout — stopped."));
    }
}

bool ServoDriver::isMoving() {
    return _moving;
}

long ServoDriver::getPosition() {
    return _currentStop;
}

void ServoDriver::setHome() {
    _currentStop = 0;
    _moving = false;
    stop();
    DEBUG_PRINTLN(F("Servo home set."));
}

void ServoDriver::enable(bool on) {
    _enabled = on;
    if (!on) {
        _servo.detach();
    } else {
        _servo.attach(PIN_SERVO);
        stop();
    }
}

void ServoDriver::driveForward() {
    _servo.writeMicroseconds(1500 + SERVO_FWD_SPEED);
}

void ServoDriver::driveReverse() {
    _servo.writeMicroseconds(1500 + SERVO_REV_SPEED);
}

#endif // MOTOR_SERVO
