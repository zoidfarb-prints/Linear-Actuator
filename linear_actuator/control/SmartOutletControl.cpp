// =============================================================================
// SmartOutletControl.cpp — STUB IMPLEMENTATION
// =============================================================================

#include "SmartOutletControl.h"

#ifdef CONTROL_SMART_OUTLET

SmartOutletControl::SmartOutletControl()
    : _activeOutlet(0), _systemEnabled(true)
{
    memset(_lastActivityMs, 0, sizeof(_lastActivityMs));
}

bool SmartOutletControl::begin() {
    // TODO: Initialize communication bus to outlet sensors
    // Example placeholder:
    //   Wire.begin();
    //   outletExpander.begin(0x20);

    DEBUG_PRINTLN(F("SmartOutletControl: STUB — not yet implemented."));
    return false; // return true once implemented
}

int SmartOutletControl::readRequestedStop() {
    // TODO: Poll each outlet's "powered" state.
    //
    // Pseudocode for "most recent wins" logic:
    //
    // for (int i = 1; i <= SMART_OUTLET_COUNT; i++) {
    //     bool outletActive = readOutletState(i); // hardware-specific
    //     if (outletActive && !_wasActive[i]) {
    //         _lastActivityMs[i] = millis();
    //         _activeOutlet = i;
    //     }
    //     _wasActive[i] = outletActive;
    // }
    //
    // Debounce: only accept if outlet has been ON for SMART_OUTLET_DEBOUNCE_MS
    // if (millis() - _lastActivityMs[_activeOutlet] >= SMART_OUTLET_DEBOUNCE_MS) {
    //     return _activeOutlet;
    // }

    return _activeOutlet; // stub: always returns last known
}

bool SmartOutletControl::isEnabled() {
    return _systemEnabled;
}

#endif // CONTROL_SMART_OUTLET
