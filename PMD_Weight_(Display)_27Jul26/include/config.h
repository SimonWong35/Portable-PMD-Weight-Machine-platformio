#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>


// =============================================================================
// ESP-NOW Communication Configuration
// =============================================================================

// WiFi channel used by ALL nodes (master + all slaves must match).
// Allowed range: 1-13
#ifndef ESPNOW_CHANNEL
    #define ESPNOW_CHANNEL              1
#endif

// Number of slave (measure) nodes in the system
#define NUM_SLAVES                      4

// Response wait time (ms) before the master retries a request.
// Must be greater than the slave sensor reading time:
//   reading time = (SAMPLES_FOR_WEIGHT / sensor_SPS) * 1000
//   e.g. 20 samples at 40 SPS = 500 ms  ->  use 2000 ms for safe margin
#define RESPONSE_TIMEOUT_MS             2000

// How many times the master re-requests before giving up on a missing slave
#define MAX_RESPONSE_RETRIES            3

// Slave MAC addresses.
// --- HOW TO UPDATE ---
// Step 1: Note each slave module's MAC address (printed to serial on boot).
// Step 2: Fill in the array below in the same order as the slave IDs
//         (slaveID 0 goes in row 0, slaveID 1 in row 1, etc.).
// Step 3: Make sure NUM_SLAVES above matches the number of rows here.
static const uint8_t SLAVE_MACS[NUM_SLAVES][6] =
{
    {0xFC, 0xE8, 0xC0, 0xE2, 0x0B, 0x10},   // Slave 0  (slaveID = 0)
    {0xF8, 0xB3, 0xB7, 0x7A, 0x18, 0x44},   // Slave 1  (slaveID = 1)
    {0xF8, 0xB3, 0xB7, 0x7A, 0x25, 0x3C},   // Slave 2  (slaveID = 2)
    {0xF8, 0xB3, 0xB7, 0x7B, 0xDB, 0x78},   // Slave 3  (slaveID = 3)
};


// =============================================================================
// Display SPI Hardware Pins  (JC2432W328 / ST7789 board)
// =============================================================================
#define TFT_SCLK_PIN                    14
#define TFT_MOSI_PIN                    13
#define TFT_DC_PIN                      2
#define TFT_CS_PIN                      15
#define TFT_BACKLIGHT_PIN               27

// SPI bus speeds (Hz)
#define TFT_SPI_FREQ_WRITE              27000000
#define TFT_SPI_FREQ_READ               16000000


// =============================================================================
// Touch Controller Pins  (CST820 over I2C)
// =============================================================================
#define I2C_SDA                         33
#define I2C_SCL                         32
#define TP_RST                          25
#define TP_INT                          21


// =============================================================================
// Screen / LVGL Settings
// =============================================================================
// Logical screen dimensions after rotation is applied
#define SCREEN_WIDTH                    320
#define SCREEN_HEIGHT                   240

// Display rotation passed to LovyanGFX setRotation():
//   0 = portrait         1 = landscape
//   2 = portrait-flipped 3 = landscape-flipped
#define DISPLAY_ROTATION                1

// LVGL timer tick period in ms (lower = smoother but more CPU)
#define LVGL_TICK_PERIOD                5


#endif // CONFIG_H
