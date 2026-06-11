// =============================================================================
// StepperShieldDriver.h — Stepper via Adafruit Motor Shield V2 (I2C)
// Requires: Adafruit Motor Shield V2 library, AccelStepper library
// =============================================================================

#pragma once
#include "MotorDriver.h"
#include "config.h"

#ifdef MOTOR_STEPPER_SHIELD

#include <AccelStepper.h>
#include <Adafruit_MotorShield.h>

class StepperShieldDriver : public MotorDriver {
public:
    StepperShieldDriver();
    bool begin() override;
    void startHoming() override;
    void moveTo(long targetSteps) override;
    void stop() override;
    void update() override;
    bool isMoving() override;
    long getPosition() override;
    void setHome() override;
    void enable(bool on) override;

private:
    Adafruit_MotorShield _shield;
    Adafruit_StepperMotor* _motor;
    AccelStepper* _stepper;
    bool _homing;
    bool _enabled;

    // AccelStepper forward/backward callbacks (required for shield integration)
    static StepperShieldDriver* _instance;
    static void stepForward();
    static void stepBackward();
};

#endif // MOTOR_STEPPER_SHIELD
