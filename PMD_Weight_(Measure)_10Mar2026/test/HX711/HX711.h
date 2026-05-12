#ifndef HX711_h
#define HX711_h

#include "Arduino.h"

class HX711 {
    private:
        byte PD_SCK;
        byte DOUT;
        byte GAIN;
        long OFFSET = 0;
        float SCALE = 1;

    public:
        HX711();
        void begin(byte dout, byte pd_sck, byte gain = 128);
        bool is_ready();
        long read();
        long read_average(byte times = 10);
        float get_units(byte times = 1);
        void tare(byte times = 10);
        void set_scale(float scale = 1.f);
        void set_offset(long offset = 0);
        void power_down();
        void power_up();
        bool wait_ready_timeout(unsigned long timeout = 1000, unsigned long delay_ms = 0);
};

#endif

