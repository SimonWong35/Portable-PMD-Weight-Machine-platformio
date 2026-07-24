#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>


// ----------------- Important information -------------------------------
// 2 Steps to update the Master MAC address and slave ID.
// ---Step 1: to update the slave ID.
// --- Step 2:  to update the Master MAC address.


// -----------------------------------------------------------------------------
// Weight Sensor Selection
// Set in platformio.ini  build_flags:  -DUSE_NAU7802  or  -DUSE_HX711
// -----------------------------------------------------------------------------
#if defined(USE_HX711) && defined(USE_NAU7802)
  #error "Select only one sensor: use -DUSE_HX711 or -DUSE_NAU7802 in platformio.ini build_flags"
#endif
#if !defined(USE_HX711) && !defined(USE_NAU7802)
  #error "No sensor selected: add -DUSE_HX711 or -DUSE_NAU7802 to platformio.ini build_flags"
#endif


// -----------------------------------------------------------------------------
// Pin Definitions (ESP32 Wemos LOLIN32 Lite / DOIT Kit V1)
// -----------------------------------------------------------------------------
#define LOADCELL_DOUT_PIN           19  // Data Output pin
#define LOADCELL_SCK_PIN            18  // Clock Input pin
#define BUTTON_PIN                  33  // Optional: Physical tare button
#define RED_LED_PIN                 4
#define GREEN_LED_PIN               16


// -----------------------------------------------------------------------------
// ESP-NOW Communication Configuration
// -----------------------------------------------------------------------------
#define MY_SLAVE_ID                 1
static const uint8_t MASTER_MAC[] = {0x88, 0x57, 0x21, 0x2D, 0x99, 0x20}; // Use 'static const' to keep the variable local to each file that includes config.h


// -----------------------------------------------------------------------------
// Idle time Configuration
// -----------------------------------------------------------------------------
static const uint32_t IDLE_TIMEOUT_MS = 40000;      // 40 seconds
static const uint32_t TIME_TO_SLEEP_MS = 3000;      // 3 seconds


// -----------------------------------------------------------------------------
// Weight scale Calibration parameters Configuration
// -----------------------------------------------------------------------------
static const float KNOWN_WEIGHT = 10.0f;      // calibration weight in kg
                                               // getWeight() will return kg when this is used



// -----------------------------------------------------------------------------
// I2C OLED Display parameters Configuration
// -----------------------------------------------------------------------------
static const uint8_t    DEFAULT_I2C_ADDRESS     = 0x3C;
static const int        DEFAULT_SDA_PIN         = 23;
static const int        DEFAULT_SCL_PIN         = 22;
static const int        DEFAULT_WIDTH           = 128;
static const int        DEFAULT_HEIGHT          = 64;
static const uint8_t    CHAR_WIDTH              = 6;
static const uint8_t    CHAR_HEIGHT             = 8;
static const uint8_t    TEXT_SIZE_1             = 1;
static const uint8_t    TEXT_SIZE_2             = 2;
static const bool       CLEAR_DISPLAY           = true;
static const bool       NO_CLEAR_DISPLAY        = false;



// -----------------------------------------------------------------------------
// Storage Configuration
// Mirrors Example7_ExternalCalibration EEPROM layout:
//   LOCATION_CALIBRATION_FACTOR = 0   (float,   4 bytes, addresses  0– 3)
//   LOCATION_ZERO_OFFSET        = 20  (int32_t, 4 bytes, addresses 20–23)
// "Must be more than 4 away from previous spot" — 20 provides safe spacing.
// -----------------------------------------------------------------------------
#define EEPROM_ADDR                 0       // Base address passed to WeightSensor constructor
#define EEPROM_SIZE                 512     // Standard ESP32 EEPROM partition size
#define CALIBRATION_ADDR            0       // float calibration factor  (4 bytes, addr  0– 3)
#define ZERO_OFFSET_ADDR            20      // int32_t zero offset       (4 bytes, addr 20–23)




// -----------------------------------------------------------------------------
// Calibration Defaults
// -----------------------------------------------------------------------------
#define DEFAULT_CAL_FACTOR       1.0f // Initial factor before calibration

// -----------------------------------------------------------------------------
// Sensor Stability Settings
// -----------------------------------------------------------------------------
#define SAMPLES_FOR_WEIGHT       20   // Number of readings to average for output (Example7 uses 20 at 40SPS = 2Hz)
#define SAMPLES_FOR_TARE         10   // More samples for a more accurate zero
#define STABILITY_DELAY_MS       2000 // Delay to allow weight to settle

// -----------------------------------------------------------------------------
// Hardware Sanity Thresholds (L6P-C3-150kg specific)
// -----------------------------------------------------------------------------
#define RAW_LOWER_THRESHOLD      -4000
#define RAW_UPPER_THRESHOLD      9000000


// -----------------------------------------------------------------------------
// NAU7802 Hardware Configuration (active when -DUSE_NAU7802 in build_flags)
//
// Sample rate enum (NAU7802_SPS_Values):  10SPS=0, 20SPS=1, 40SPS=2, 80SPS=3, 320SPS=7
// Gain enum       (NAU7802_Gain_Values):  x1=0, x2=1, x4=2, x8=3, x16=4, x32=5, x64=6, x128=7
//
// NAU7802_CFG_CAL_TIMEOUT_MS must exceed (NAU7802_CFG_AVG_SAMPLES / SPS) * 1000
//   e.g. 64 samples at 40SPS = 1600ms -> 3000ms provides adequate margin.
// -----------------------------------------------------------------------------
#if defined(USE_NAU7802)
  #define NAU7802_CFG_SAMPLE_RATE       2       // NAU7802_SPS_40
  #define NAU7802_CFG_GAIN              5       // NAU7802_GAIN_32  -- reduced from 128 to fix ADC saturation
  #define NAU7802_CFG_AVG_SAMPLES       64      // samples used for tare and calibration
  #define NAU7802_CFG_CAL_TIMEOUT_MS    3000    // must be > (AVG_SAMPLES / SPS) * 1000
#endif


#endif

/*
  NAU7802 Gain Values (NAU7802_Gain_Values)
  #define value	    Enum constant	        Gain
  0	                NAU7802_GAIN_1	      x1
  1                 NAU7802_GAIN_2	      x2
  2                 NAU7802_GAIN_4	      x4
  3	                NAU7802_GAIN_8	      x8
  4                 NAU7802_GAIN_16	      x16
  5                 NAU7802_GAIN_32	      x32
  6                 NAU7802_GAIN_64	      x64
  7                 NAU7802_GAIN_128	    x128 ← current


*/

