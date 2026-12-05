#pragma once

#include <Arduino.h>

class Dps310 {
public:
    bool begin();
    bool process(float& altitudeM);
    bool isPresent() const { return _present; }

private:
    bool     _present = false;
    uint32_t _lastSampleMs = 0;
};

extern Dps310 Baro;
