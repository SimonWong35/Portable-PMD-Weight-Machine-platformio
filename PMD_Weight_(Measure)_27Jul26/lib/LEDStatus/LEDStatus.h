#ifndef LED_STATUS_H
#define LED_STATUS_H

#include <Arduino.h>

class LEDStatus 
{
    public:
        enum GreenPattern 
        {
            G_OFF,
            G_POWER_UP,     // Blink twice
            G_HEARTBEAT,    // 0.2s ON, 0.8s OFF
            G_TROUBLE       // Solid ON
        };

        enum RedPattern 
        {
            R_OFF,
            R_SENSOR_READ,  // 0.2s ON, 0.2s OFF
            R_SENSOR_CAL,   // 0.9s ON, 0.1s OFF
            R_DEEP_SLEEP,   // Blink twice
            R_TROUBLE       // Solid ON
        };

        LEDStatus(uint8_t greenPin, uint8_t redPin, bool greenActiveHigh = true, bool redActiveHigh = true);

        void begin();
        void setGreenPattern(GreenPattern p);
        void setRedPattern(RedPattern p);

    private:
        // Task Thunks for FreeRTOS
        static void greenTaskThunk(void *param);
        static void redTaskThunk(void *param);
        
        void greenLoop();
        void redLoop();

        // Hardware
        uint8_t _greenPin, _redPin;
        bool _greenActiveHigh, _redActiveHigh;

        // State Management
        GreenPattern _gPattern = G_OFF;
        RedPattern   _rPattern = R_OFF;
        SemaphoreHandle_t _mutex;

        // Hardware abstraction helpers
        inline void greenOn()  { digitalWrite(_greenPin, _greenActiveHigh ? HIGH : LOW); }
        inline void greenOff() { digitalWrite(_greenPin, _greenActiveHigh ? LOW : HIGH); }
        inline void redOn()    { digitalWrite(_redPin,   _redActiveHigh   ? HIGH : LOW); }
        inline void redOff()   { digitalWrite(_redPin,   _redActiveHigh   ? LOW : HIGH); }
};

#endif