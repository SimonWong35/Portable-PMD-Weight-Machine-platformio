#ifndef BUTTON_WAKE_EXT0_H
#define BUTTON_WAKE_EXT0_H

#include <Arduino.h>
#include <esp_sleep.h>

class ButtonWakeEXT0 
{
  public:
      enum Level { WakeLow = 0, WakeHigh = 1 };

      struct ButtonConfig 
      {
          uint16_t debounceMs;
          uint16_t longPressMs;
          ButtonConfig(uint16_t d = 40, uint16_t l = 800) : debounceMs(d), longPressMs(l) {}
      };

      ButtonWakeEXT0(gpio_num_t pin = GPIO_NUM_33, Level wakeLevel = WakeLow, ButtonConfig cfg = ButtonConfig());

      void begin(void (*shortPressCb)(void), void (*longPressCb)(void));
      void update();
      void enterDeepSleep(uint64_t sleepTimeUs = 0);
      bool isWakeFromExt0() const;

  private:
      gpio_num_t _pin;
      Level _wakeLevel;
      ButtonConfig _cfg;
      void (*_shortCb)(void);
      void (*_longCb)(void);

      uint32_t _lastDebounceMillis = 0;
      bool _lastStableState = false;
      bool _pressed = false;
      uint32_t _pressStartMs = 0;

      bool readButton() const;
};
#endif
