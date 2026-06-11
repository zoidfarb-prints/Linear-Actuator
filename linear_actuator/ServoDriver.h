// =============================================================================
// ServoDriver.h — Continuous rotation servo motor driver
// Uses built-in Arduino Servo library
// Position tracking is time-based (no encoder); works best with detent feedback
// =============================================================================

#pragma once
#include "MotorDriver.h"
#include "config.h"

#ifdef MOTOR_SERVO

#include <Servo.h>

class ServoDriver : public MotorDriver {
public:
    ServoDriver();
    bool begin() override;
    void startHoming() override;
    void moveTo(long targetSteps) override;  // targetSteps ignored; travel by time/detent
    void stop() override;
    void update() override;
    bool isMoving() override;
    long getPosition() override;             // Returns logical stop index, not steps
    void setHome() override;
    void enable(bool on) override;

    // Direction helpers
    void driveForward();
    void driveReverse();

private:
    Servo _servo;
    bool _moving;
    bool _enabled;
    long _currentStop;
    unsigned long _moveStartMs;
};

#endif // MOTOR_SERVO
