// =============================================================================
// SmartOutletControl.h — Smart outlet priority control (STUB)
//
// Concept: Each tool position has a "smart outlet" that reports when a device
// is powered on. The most recently powered device wins and drives the actuator
// to its position. Research needed: hardware (smart plugs with GPIO/signal
// output or current sensors), communication protocol (I2C expander, 433MHz,
// Zigbee, etc.), and debounce strategy.
//
// This stub provides the interface; fill in begin() and readRequestedStop()
// once hardware is selected.
// =============================================================================

#pragma once
#include "ControlInput.h"
#include "../config.h"

#ifdef CONTROL_SMART_OUTLET

class SmartOutletControl : public ControlInput {
public:
    SmartOutletControl();
    bool begin() override;
    int readRequestedStop() override;
    bool isEnabled() override;

private:
    int _activeOutlet;      // index of last powered outlet (0 = none)
    bool _systemEnabled;    // master enable flag (can be set externally)
    unsigned long _lastActivityMs[SMART_OUTLET_COUNT + 1]; // timestamps

    // TODO: add hardware-specific fields here (e.g., SPI/I2C expander, UART handle)
};

#endif // CONTROL_SMART_OUTLET
