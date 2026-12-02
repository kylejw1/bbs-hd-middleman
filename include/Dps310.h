#pragma once

#include <Arduino.h>
#include "Config.h"

class Dps310 {
public:

    bool begin();
    bool process(float& altitudeM);
    bool isPresent() const { return _present; }

private:
    bool     _present = false;
};

extern Dps310 Baro;
