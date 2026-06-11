// =============================================================================
// ControlInput.h — Abstract control input interface
// =============================================================================

#pragma once
#include <Arduino.h>

class ControlInput {
public:
    virtual ~ControlInput() {}

    // Initialize hardware. Call once in setup().
    virtual bool begin() = 0;

    // Call every loop(). Returns the currently requested stop index (0-7).
    // 0 = disabled/home. Returns -1 if no valid selection.
    virtual int readRequestedStop() = 0;

    // True if the system enable toggle is ON.
    virtual bool isEnabled() = 0;
};
