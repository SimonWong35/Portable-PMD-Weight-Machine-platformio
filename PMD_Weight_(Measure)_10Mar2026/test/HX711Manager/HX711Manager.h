#ifndef HX711_MANAGER_H
#define HX711_MANAGER_H

#include <Arduino.h>
#include "HX711.h" 

class HX711Manager 
{
  public:
      HX711Manager(uint8_t dout_pin, uint8_t sck_pin);
      void begin(float scale = 1.0f, long offset = 0);
      float readWeight();
      long readRaw();
      void tare(uint8_t samples = 10);
      bool isReady() { return _hx.is_ready(); }

  private:
      HX711 _hx;
      uint8_t _dout, _sck;
};
#endif
