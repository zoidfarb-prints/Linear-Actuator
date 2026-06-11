// =============================================================================
// StepperTMC2209Driver.cpp
// =============================================================================

#include "StepperTMC2209Driver.h"

#ifdef MOTOR_STEPPER_TMC2209

// On Mega: Serial1 (pins 18 TX, 19 RX) — wire PDN_UART via 1kΩ to TX, connect RX to same net
// On Nano: swap Serial1 for SoftwareSerial (edit here and instantiate below)
// #include <SoftwareSerial.h>
// SoftwareSerial tmc_serial(10, 11); // RX, TX

StepperTMC2209Driver::StepperTMC2209Driver()
    : _driver(Serial1, TMC2209_R_SENSE, TMC2209_ADDRESS),
      _stepper(AccelStepper::DRIVER, PIN_TMC_STEP, PIN_TMC_DIR),
      _homing(false),
      _enabled(false)
{}

bool StepperTMC2209Driver::begin() {
    // Configure enable pin
    pinMode(PIN_TMC_EN, OUTPUT);
    digitalWrite(PIN_TMC_EN, HIGH); // disabled until configured

    // Init UART
    Serial1.begin(115200); // Mega hardware serial
    // tmc_serial.begin(115200); // Uncomment for Nano SoftwareSerial

    // Configure driver
    _driver.begin();
    _driver.toff(5);                            // Enable driver (must be > 0)
    _driver.rms_current(TMC2209_CURRENT_MA);
    _driver.microsteps(MICROSTEPS);
    _driver.en_spreadCycle(false);              // StealthChop (quiet)
    _driver.pwm_autoscale(true);

    // Verify comms
    uint8_t version = _driver.version();
    if (version == 0x00 || version == 0xFF) {
        DEBUG_PRINTLN(F("TMC2209 not responding on UART! Check wiring."));
        return false;
    }
    DEBUG_PRINT(F("TMC2209 version: 0x"));
    DEBUG_PRINTLN(version, HEX);

    // Configure AccelStepper
    _stepper.setMaxSpeed(MAX_SPEED_STEPS_PER_SEC);
    _stepper.setAcceleration(ACCELERATION_STEPS_PER_SEC2);

    // Enable driver
    enable(true);

    DEBUG_PRINTLN(F("StepperTMC2209Driver initialized."));
    return true;
}

void StepperTMC2209Driver::startHoming() {
    _homing = true;

#ifdef FEEDBACK_SENSORLESS
    // Enable StallGuard for sensorless detection
    _driver.en_spreadCycle(true);   // SpreadCycle required for StallGuard
    _driver.SGTHRS(TMC2209_STALL_THRESHOLD);
    _driver.TCOOLTHRS(0xFFFFF);     // Enable CoolStep/StallGuard at all speeds
#endif

    _stepper.setSpeed(HOMING_SPEED_STEPS_PER_SEC * HOME_DIRECTION);
    DEBUG_PRINTLN(F("Homing started (TMC2209)."));
}

void StepperTMC2209Driver::moveTo(long targetSteps) {
    _homing = false;

#ifdef FEEDBACK_SENSORLESS
    // Switch back to StealthChop for quiet running
    _driver.en_spreadCycle(false);
    _driver.TCOOLTHRS(0); // Disable StallGuard during normal motion
#endif

    _stepper.moveTo(targetSteps);
    DEBUG_PRINT(F("Moving to step: "));
    DEBUG_PRINTLN(targetSteps);
}

void StepperTMC2209Driver::stop() {
    _stepper.stop();
    _homing = false;
}

void StepperTMC2209Driver::update() {
    if (!_enabled) return;

    if (_homing) {
        _stepper.runSpeed();
    } else {
        _stepper.run();
    }
}

bool StepperTMC2209Driver::isMoving() {
    return (_homing || _stepper.distanceToGo() != 0);
}

long StepperTMC2209Driver::getPosition() {
    return _stepper.currentPosition();
}

void StepperTMC2209Driver::setHome() {
    _stepper.setCurrentPosition(0);
    _homing = false;
    DEBUG_PRINTLN(F("Home position set."));
}

void StepperTMC2209Driver::enable(bool on) {
    _enabled = on;
    digitalWrite(PIN_TMC_EN, on ? LOW : HIGH); // Active LOW
}

bool StepperTMC2209Driver::isStalled() {
#ifdef FEEDBACK_SENSORLESS
    // SG_RESULT in DRV_STATUS: low value = high load/stall
    uint32_t drv_status = _driver.DRV_STATUS();
    bool stallFlag = (drv_status >> 24) & 0x01; // bit 24 = stallguard flag
    return stallFlag;
#else
    return false;
#endif
}

#endif // MOTOR_STEPPER_TMC2209
