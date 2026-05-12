#ifndef WEIGHT_SENSOR_H
#define WEIGHT_SENSOR_H

#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"

#if defined(USE_NAU7802)
  #include <Wire.h>
  #include <SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h>
#elif defined(USE_HX711)
  #include "HX711.h"
#endif

class WeightSensor
{
    private:
        #if defined(USE_NAU7802)
            NAU7802 _scale;
        #elif defined(USE_HX711)
            HX711   _scale;
        #endif

        int     _dout, _sck;        // used by HX711; ignored by NAU7802
        int     _eepromAddr;
        float   _calibrationFactor;
        bool    _settingsDetected;  // true when non-default cal values are loaded

    public:
        // Constructor
        WeightSensor(int dout, int sck, int eepromAddr = 0);

        // ---- Initialisation -------------------------------------------------
        // Step 1 — power up sensor and initialise EEPROM.
        //          Wire.begin() / Wire.setClock() must be done by the caller first.
        //          Returns false if the sensor does not respond.
        bool begin();

        // NAU7802 hardware configuration — call after begin(), before loadSettings().
        // No-ops when USE_HX711 is active.
        bool setSampleRate(uint8_t rate);   // NAU7802_SPS_Values enum value
        bool setGain(uint8_t gain);         // NAU7802_Gain_Values enum value
        bool setLDO(uint8_t ldo);           // NAU7802_LDO_Values  enum value

        // Step 2a — re-calibrate AFE at the configured gain/SPS/LDO settings.
        // Required by the library after any change to gain, SPS, or channel.
        // Must be called after setSampleRate/setGain/setLDO and before loadSettings().
        // No-op when USE_HX711 is active.
        bool calibrateAFE();

        // Step 2b — restore calibration factor + zero offset from EEPROM.
        //          Mirrors readSystemSettings() in Example7_ExternalCalibration.
        //          Must be called after begin(), hardware configuration, and calibrateAFE().
        void loadSettings();

        // ---- Calibration ----------------------------------------------------
        // tare()      — hardware external offset (calibrateAFE). Does NOT save.
        // calibrate() — compute calibration factor.       Does NOT save.
        // saveSettings() — saves BOTH factor + offset to EEPROM in one shot.
        //                  Mirrors recordSystemSettings() in Example7.
        //                  Call after tare() + calibrate() are both complete.
        void tare();
        void calibrate(float knownWeight_kg);   // unit must match KNOWN_WEIGHT in config.h
        void saveSettings();

        // ---- Core functionality ---------------------------------------------
        bool  isConnected();
        long  getRawValue();
        float getWeight(int readings = 1);
        float getAverage(int times);

        // ---- Getters --------------------------------------------------------
        float getCalibrationFactor();
        float getComputedWeight();

        // Returns true when loaded calibration values are non-default.
        // Mirrors the settingsDetected flag in Example7_ExternalCalibration.
        bool  isCalibrated();
};

#endif
