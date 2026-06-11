// =============================================================================
// DCMotorDriver.h — DC gear motor via Adafruit Motor Shield V2 (I2C)
// Requires: Adafruit Motor Shield V2 library
// Position tracking is time-based / detent-based (no encoder)
// =============================================================================

#pragma once
#include "MotorDriver.h"
#include "config.h"

#ifdef MOTOR_DC_SHIELD

#include <Adafruit_MotorShield.h>

class DCMotorDriver : public MotorDriver {
public:
    DCMotorDriver();
    bool begin() override;
    void startHoming() override;
    void moveTo(long targetSteps) override;  // direction only; stopped by feedback
    void stop() override;
    void update() override;
    bool isMoving() override;
    long getPosition() override;             // Returns logical stop index
    void setHome() override;
    void enable(bool on) override;

    void driveForward();
    void driveReverse();

private:
    Adafruit_MotorShield _shield;
    Adafruit_DCMotor* _motor;
    bool _moving;
    bool _enabled;
    long _currentStop;
    unsigned long _moveStartMs;
};

#endif // MOTOR_DC_SHIELD
