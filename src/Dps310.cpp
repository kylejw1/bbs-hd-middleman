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
    return true;
}

bool Dps310::process(float &altitudeM) {
    if (!_present) {
        return false;
    }

    float temperatures[DPS__FIFO_SIZE];
    float pressures[DPS__FIFO_SIZE];

    uint8_t temperatureCount;
    uint8_t pressureCount;
    float mostRecentPressure;
    float mostRecentTemperature;
    bool foundPressure = false;
    bool foundTemperature = false;

    do {
        temperatureCount = DPS__FIFO_SIZE;
        pressureCount = DPS__FIFO_SIZE;
        const int16_t readErr = sensor.getContResults(
            temperatures, 
            temperatureCount,
            pressures, 
            pressureCount
        );
        if (readErr != DPS__SUCCEEDED) {
            Debug.tracef("[BARO] read failed: %d", readErr);
            return false;
        }
        if (pressureCount > 0) {
            mostRecentPressure = pressures[pressureCount - 1];
            foundPressure = true;
        }
        if (temperatureCount > 0) {
            mostRecentTemperature = temperatures[temperatureCount - 1];
            foundTemperature = true;
        }
    // It's important to loop through until the fifo is empty
    // because according to the dps310 docs it will fill up and stop
    // accepting new data.
    } while((temperatureCount + pressureCount) >= DPS__FIFO_SIZE);

    if (foundTemperature) {
        Serial.printf("[BARO] %.1f C\n", mostRecentTemperature);
        Debug.tracef("[BARO] %.1f C", mostRecentTemperature);
    }

    if (!foundPressure) {
        return false;
    }

    altitudeM = 44330.0f * (1.0f - powf((mostRecentPressure / 100.0f) / kSeaLevelHpa, 0.1903f));

    Serial.printf("[BARO] %.1f m (%.1f hPa)\n", altitudeM, mostRecentPressure / 100.0f);
    Debug.tracef("[BARO] %.1f m (%.1f hPa)", altitudeM, mostRecentPressure / 100.0f);

    Telemetry.updateBaro(altitudeM);
    return true;
}
