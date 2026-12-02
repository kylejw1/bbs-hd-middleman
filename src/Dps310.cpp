#include "Dps310.h"

#include <Adafruit_DPS310.h>
#include <Wire.h>
#include <math.h>

#include "DebugLog.h"
#include "Telemetry.h"

Dps310 Baro;

static Adafruit_DPS310 dps;

bool Dps310::begin() {
    Wire.begin(DPS310_SDA_PIN, DPS310_SCL_PIN);

    if (!dps.begin_I2C(DPS310_I2CADDR_DEFAULT, &Wire)) {
        Serial.printf("[BARO] no DPS310 on SDA %d / SCL %d\n",
            DPS310_SDA_PIN, DPS310_SCL_PIN);
        return false;
        
    }

    dps.configurePressure(DPS310_16HZ, DPS310_16SAMPLES);
    dps.configureTemperature(DPS310_16HZ, DPS310_16SAMPLES);
    dps.setMode(DPS310_CONT_PRESTEMP);

    Serial.printf("[BARO] DPS310 at 0x%02X, SDA %d / SCL %d\n",
                  DPS310_I2CADDR_DEFAULT, DPS310_SDA_PIN, DPS310_SCL_PIN);
    _present = true;
    return true;
}

bool Dps310::process(float &altitudeM) {

    if (!_present) {
        return false;
    }

    if (!dps.pressureAvailable()) {
        return false;
    }

    while(dps.pressureAvailable()) {
        altitudeM = dps.readAltitude(1020); // Calgary in this range usually
    }


    Debug.tracef("[BARO] Read altitue %f\n", altitudeM);

    Telemetry.updateBaro(altitudeM);
    return true;
}
