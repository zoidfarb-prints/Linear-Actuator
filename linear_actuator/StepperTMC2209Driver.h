// =============================================================================
// StepperTMC2209Driver.h — Stepper via TMC2209 (STEP/DIR + UART)
// Requires: TMCStepper library, AccelStepper library
// =============================================================================

#pragma once
#include "MotorDriver.h"
#include "config.h"

#ifdef MOTOR_STEPPER_TMC2209

#include <TMCStepper.h>
#include <AccelStepper.h>

class StepperTMC2209Driver : public MotorDriver {
public:
    StepperTMC2209Driver();
    bool begin() override;
    void startHoming() override;
    void moveTo(long targetSteps) override;
    void stop() override;
    void update() override;
    bool isMoving() override;
    long getPosition() override;
    void setHome() override;
    void enable(bool on) override;

    // Sensorless homing: check StallGuard flag via UART
    bool isStalled();

private:
    TMC2209Stepper _driver;
    AccelStepper _stepper;
    bool _homing;
    bool _enabled;
};

#endif // MOTOR_STEPPER_TMC2209
