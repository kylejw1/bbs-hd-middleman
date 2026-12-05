#include "Dps310.h"

#include <Dps3xx.h>
#include <Wire.h>
#include <math.h>

#include "Config.h"
#include "DebugLog.h"
#include "Telemetry.h"

Dps310 Baro;

static Dps3xx sensor;

static constexpr float kSeaLevelHpa = 1020.0f;

bool Dps310::begin() {
    Wire.begin(DPS310_SDA_PIN, DPS310_SCL_PIN);
    sensor.begin(Wire, DPS__STD_SLAVE_ADDRESS);

    const int16_t startErr = sensor.startMeasureBothCont(
        DPS__MEASUREMENT_RATE_16, DPS__OVERSAMPLING_RATE_16,
        DPS__MEASUREMENT_RATE_16, DPS__OVERSAMPLING_RATE_16);
    if (startErr != DPS__SUCCEEDED) {
        Serial.printf("[BARO] start failed: %d\n", startErr);
        Debug.tracef("[BARO] start failed: %d", startErr);
        return false;
    }

    Serial.println("[BARO] started at 16 Hz / 16x");
    Debug.trace("[BARO] started at 16 Hz / 16x");
    _present = true;
    _lastSampleMs = 0;
    return true;
}

bool Dps310::process(float &altitudeM) {
    if (!_present) {
        return false;
    }

    const uint32_t now = millis();
    if (now - _lastSampleMs < 100) {
        return false;
    }
    _lastSampleMs = now;

    float temperatures[DPS__FIFO_SIZE];
    float pressures[DPS__FIFO_SIZE];
    uint8_t temperatureCount = 0;
    uint8_t pressureCount = 0;

    const int16_t readErr = sensor.getContResults(temperatures, temperatureCount,
                                                  pressures, pressureCount);
    if (readErr != DPS__SUCCEEDED) {
        Debug.tracef("[BARO] read failed: %d", readErr);
        return false;
    }
    if (pressureCount == 0) {
        static uint32_t emptyReads = 0;
        if (++emptyReads == 10) {
            Serial.println("[BARO] no pressure samples");
            Debug.trace("[BARO] no pressure samples");
        }
        return false;
    }

    const float pressurePa = pressures[pressureCount - 1];
    if (pressurePa < 30000.0f || pressurePa > 120000.0f) {
        return false;
    }

    altitudeM = 44330.0f * (1.0f - powf((pressurePa / 100.0f) / kSeaLevelHpa, 0.1903f));

    Serial.printf("[BARO] %.1f m (%.1f hPa)\n", altitudeM, pressurePa / 100.0f);
    Debug.tracef("[BARO] %.1f m (%.1f hPa)", altitudeM, pressurePa / 100.0f);

    Telemetry.updateBaro(altitudeM);
    return true;
}
