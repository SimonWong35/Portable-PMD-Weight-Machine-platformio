#include "HX711.h"

// For ESP32 timing protection
#if defined(ARDUINO_ARCH_ESP32)
#include <soc/rtc.h>
portMUX_TYPE hxMux = portMUX_INITIALIZER_UNLOCKED;
#endif

long HX711::read() {
    wait_ready_timeout(200);

    unsigned long value = 0;
    uint8_t data[3] = { 0 };

#if defined(ARDUINO_ARCH_ESP32)
    portENTER_CRITICAL(&hxMux); // CRITICAL: Stop ESP32 from interrupting DOUT read
#endif

    for (int i = 2; i >= 0; i--) {
        for (int j = 7; j >= 0; j--) {
            digitalWrite(SCK_PIN, HIGH);
            delayMicroseconds(1);
            if (digitalRead(DOUT_PIN)) data[i] |= (1 << j);
            digitalWrite(SCK_PIN, LOW);
            delayMicroseconds(1);
        }
    }

    // Set gain for next read
    for (int i = 0; i < GAIN; i++) {
        digitalWrite(SCK_PIN, HIGH);
        delayMicroseconds(1);
        digitalWrite(SCK_PIN, LOW);
        delayMicroseconds(1);
    }

#if defined(ARDUINO_ARCH_ESP32)
    portEXIT_CRITICAL(&hxMux);
#endif

    // Sign extend for 24-bit to 32-bit
    uint8_t filler = (data[2] & 0x80) ? 0xFF : 0x00;
    value = (static_cast<unsigned long>(filler) << 24) |
            (static_cast<unsigned long>(data[2]) << 16) |
            (static_cast<unsigned long>(data[1]) << 8)  |
            static_cast<unsigned long>(data[0]);

    return static_cast<long>(value);
}
