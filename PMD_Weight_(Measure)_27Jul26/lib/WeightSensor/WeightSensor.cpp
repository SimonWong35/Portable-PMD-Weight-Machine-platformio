#include "WeightSensor.h"

WeightSensor::WeightSensor(int dout, int sck, int eepromAddr)
    : _dout(dout), _sck(sck), _eepromAddr(eepromAddr),
      _calibrationFactor(1.0f), _settingsDetected(false) {}


// =============================================================================
// begin()
// Mirrors Example7 setup(): powers up the sensor and initialises EEPROM.
// Wire.begin() / Wire.setClock() must already be done by the caller.
// setSampleRate / setGain / setLDO must be called AFTER begin().
// loadSettings() must be called AFTER hardware configuration.
// Returns false if the sensor does not respond on the I2C bus.
// =============================================================================
bool WeightSensor::begin()
{
    EEPROM.begin(EEPROM_SIZE);  // matches EEPROM.begin(EEPROM_SIZE) in Example7 setup()

    #if defined(USE_NAU7802)
        // Power up + internal AFE calibration.
        // Wire is already initialised by the caller (main.cpp).
        // begin(Wire, reset=true) resets all registers then runs calibrateAFE internally.
        // If the load cell is not yet connected the internal calibration can fail even
        // when the device IS on the bus. isConnected() is a reliable presence check.
        if (!_scale.begin())
        {
            // Fallback: device may be present but internal calibration failed.
            // Check pure I2C connectivity before declaring total failure.
            if (!_scale.isConnected())
                return false;   // device genuinely not found — wiring fault
            // Device found but calibration failed — continue and let the user
            // perform a manual calibration via the long-press button.
        }
        return true;

    #elif defined(USE_HX711)
        _scale.begin(_dout, _sck);
        pinMode(_dout, INPUT_PULLUP);
        return true;    // HX711 has no I2C connectivity check
    #endif
}


// =============================================================================
// setSampleRate() / setGain() / setLDO()  — NAU7802 only, no-op for HX711.
// Must be called after begin() and before loadSettings().
// =============================================================================
bool WeightSensor::setSampleRate(uint8_t rate)
{
    #if defined(USE_NAU7802)
        return _scale.setSampleRate(rate);
    #else
        return true;
    #endif
}

bool WeightSensor::setGain(uint8_t gain)
{
    #if defined(USE_NAU7802)
        return _scale.setGain(gain);
    #else
        return true;
    #endif
}

bool WeightSensor::setLDO(uint8_t ldo)
{
    #if defined(USE_NAU7802)
        return _scale.setLDO(ldo);
    #else
        return true;
    #endif
}


// =============================================================================
// calibrateAFE()
// Re-calibrates the analog front end at the current gain/SPS/LDO settings.
// The library documents: "It is recommended that the AFE be re-calibrated any
// time the gain, SPS, or channel number is changed."
// begin() runs calibrateAFE at its default settings (GAIN_128/SPS_80/LDO_3V3).
// Call this after setSampleRate/setGain/setLDO and before loadSettings() so that
// the internal offset corrections match the actual hardware configuration.
// =============================================================================
bool WeightSensor::calibrateAFE()
{
    #if defined(USE_NAU7802)
        return _scale.calibrateAFE(); // NAU7802_CALMOD_INTERNAL (default)

    #else
        return true;  // HX711 has no AFE calibration
    #endif
}


// =============================================================================
// loadSettings()
// Mirrors readSystemSettings() in Example7_ExternalCalibration.
// Reads calibration factor and zero offset from EEPROM and pushes them to the
// sensor. Freshly-erased EEPROM reads as 0xFFFFFFFF — treated as "not set" and
// replaced with a safe default (written back so subsequent reads are consistent).
// Sets _settingsDetected: false when either value is still at its default.
// =============================================================================
void WeightSensor::loadSettings()
{
    #if defined(USE_NAU7802)
        float   calFactor;
        int32_t zeroOffset;

        // --- Calibration factor ---
        EEPROM.get(_eepromAddr + CALIBRATION_ADDR, calFactor);
        if ((uint32_t&)calFactor == 0xFFFFFFFFU || isnan(calFactor))
        {
            calFactor = 1.0f;
            EEPROM.put(_eepromAddr + CALIBRATION_ADDR, calFactor);
        }

        // --- Zero offset (software _zeroOffset, mirrors Example7 getZeroOffset) ---
        EEPROM.get(_eepromAddr + ZERO_OFFSET_ADDR, zeroOffset);
        if ((uint32_t)zeroOffset == 0xFFFFFFFFU)
        {
            zeroOffset = 0;
            EEPROM.put(_eepromAddr + ZERO_OFFSET_ADDR, zeroOffset);
        }

        EEPROM.commit();

        // Push both values to the sensor (always, even when defaults).
        // Mirror Example7: setZeroOffset sets the software _zeroOffset used by
        // getWeight() — NOT the hardware OCAL1 register (setChannel1Offset).
        // Keeping the two mechanisms separate avoids overwriting the OCAL1
        // that calibrateAFE() set during setup.
        _scale.setCalibrationFactor(calFactor);
        _scale.setZeroOffset(zeroOffset);       // restores software _zeroOffset
        _calibrationFactor = calFactor;

        // settingsDetected = false when either value is still at default
        _settingsDetected = (calFactor != 1.0f && zeroOffset != 0);

    #elif defined(USE_HX711)
        float calFactor;

        EEPROM.get(_eepromAddr + CALIBRATION_ADDR, calFactor);
        if (isnan(calFactor) || calFactor == 0)
        {
            calFactor = 1.0f;
            EEPROM.put(_eepromAddr + CALIBRATION_ADDR, calFactor);
            EEPROM.commit();
        }

        _scale.set_scale(calFactor);
        _calibrationFactor = calFactor;
        _settingsDetected  = (calFactor != 1.0f);
    #endif
}


// =============================================================================
// saveSettings()
// Mirrors recordSystemSettings() in Example7_ExternalCalibration.
// Saves BOTH calibration factor and zero offset in a single commit.
// Must be called after a complete tare() + calibrate() sequence.
// =============================================================================
void WeightSensor::saveSettings()
{
    #if defined(USE_NAU7802)
        // Mirror Example7 recordSystemSettings(): save software _zeroOffset (not OCAL1).
        EEPROM.put(_eepromAddr + CALIBRATION_ADDR, _scale.getCalibrationFactor());
        EEPROM.put(_eepromAddr + ZERO_OFFSET_ADDR, _scale.getZeroOffset());
        EEPROM.commit();
        _settingsDetected = true;

    #elif defined(USE_HX711)
        EEPROM.put(_eepromAddr + CALIBRATION_ADDR, _calibrationFactor);
        EEPROM.commit();
        _settingsDetected = (_calibrationFactor != 1.0f);
    #endif
}


// =============================================================================
// isCalibrated()
// Mirrors the settingsDetected flag in Example7_ExternalCalibration.
// Returns false when either the calibration factor or zero offset is still at
// its default value (i.e. the user has never completed a calibration cycle).
// =============================================================================
bool WeightSensor::isCalibrated()
{
    return _settingsDetected;
}


// =============================================================================
// tare()
// Mirrors the first half of calibrateScale() in Example7:
//   myScale.calculateZeroOffset(64)
// Reads NAU7802_CFG_AVG_SAMPLES samples and stores the average as the software
// zero offset (_zeroOffset). This is what getWeight() subtracts before dividing
// by the calibration factor.
// Does NOT save to EEPROM — call saveSettings() when the full sequence is done.
// =============================================================================
void WeightSensor::tare()
{
    #if defined(USE_NAU7802)
        // Mirror Example7: calculateZeroOffset sets the software _zeroOffset used
        // by getWeight() and calculateCalibrationFactor(). This is distinct from
        // calibrateAFE(CALMOD_OFFSET) which writes the hardware OCAL1 register.
        _scale.calculateZeroOffset(NAU7802_CFG_AVG_SAMPLES, NAU7802_CFG_CAL_TIMEOUT_MS);

    #elif defined(USE_HX711)
        _scale.tare(10);
    #endif
}


// =============================================================================
// calibrate()
// Mirrors the second half of calibrateScale() in Example7:
//   myScale.calculateCalibrationFactor(weightOnScale, 64, 3000)
// knownWeight_kg must be in the SAME unit used for all weight readings (kg).
// The calibration factor will then be in ADC_counts/kg, so getWeight() returns kg.
// Explicit timeout required: 64 samples at 40SPS = 1600ms > default 1000ms.
// Does NOT save to EEPROM — call saveSettings() when the full sequence is done.
// =============================================================================
void WeightSensor::calibrate(float knownWeight_kg)
{
    #if defined(USE_NAU7802)
        _scale.calculateCalibrationFactor(knownWeight_kg,
                                          NAU7802_CFG_AVG_SAMPLES,
                                          NAU7802_CFG_CAL_TIMEOUT_MS);
        _calibrationFactor = _scale.getCalibrationFactor();

    #elif defined(USE_HX711)
        float actualCount  = _scale.get_value(10);
        _calibrationFactor = knownWeight_kg / actualCount;
        _scale.set_scale(_calibrationFactor);
    #endif
}


// =============================================================================
// isConnected()
// =============================================================================
bool WeightSensor::isConnected()
{
    #if defined(USE_NAU7802)
        return _scale.isConnected();

    #elif defined(USE_HX711)
        if (!_scale.wait_ready_timeout(1000)) return false;
        long val = _scale.read();
        if (val <= RAW_LOWER_THRESHOLD || val >= RAW_UPPER_THRESHOLD || val == 0)
            return false;
        return true;
    #endif
}


// =============================================================================
// getRawValue()
// getReading() requires available() to be polled first (per library docs).
// getAverage(1) handles the polling internally — safe single-sample read.
// =============================================================================
long WeightSensor::getRawValue()
{
    #if defined(USE_NAU7802)
        return (long)_scale.getAverage(1);

    #elif defined(USE_HX711)
        return _scale.read();
    #endif
}


// =============================================================================
// getAverage()
// =============================================================================
float WeightSensor::getAverage(int times)
{
    #if defined(USE_NAU7802)
        return (float)_scale.getAverage((uint8_t)times);

    #elif defined(USE_HX711)
        return _scale.read_average(times);
    #endif
}


// =============================================================================
// getWeight()
// =============================================================================
float WeightSensor::getWeight(int readings)
{
    #if defined(USE_NAU7802)
        // Pass explicit timeout to prevent getAverage() returning 0 on a busy
        // FreeRTOS system. Default 1000ms is marginal for 20 samples at 40SPS
        // (500ms needed + FreeRTOS overhead). Returning 0 on timeout produces
        // a spurious reading of (-_zeroOffset / calFactor) instead of ~0 kg.
        return _scale.getWeight(true, (uint8_t)readings, NAU7802_CFG_CAL_TIMEOUT_MS);

    #elif defined(USE_HX711)
        return _scale.get_units(readings);
    #endif
}


// =============================================================================
// getCalibrationFactor()
// =============================================================================
float WeightSensor::getCalibrationFactor()
{
    #if defined(USE_NAU7802)
        return _scale.getCalibrationFactor();

    #elif defined(USE_HX711)
        return _scale.get_scale();
    #endif
}


// =============================================================================
// getComputedWeight()
// =============================================================================
float WeightSensor::getComputedWeight()
{
    #if defined(USE_NAU7802)
        return _scale.getWeight(true, 10);

    #elif defined(USE_HX711)
        float actualCount       = _scale.get_value(10);
        float calibrationFactor = getCalibrationFactor();
        return actualCount * calibrationFactor;
    #endif
}
