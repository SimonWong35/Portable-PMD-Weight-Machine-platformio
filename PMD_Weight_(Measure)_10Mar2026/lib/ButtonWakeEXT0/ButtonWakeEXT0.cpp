#include "ButtonWakeEXT0.h"

ButtonWakeEXT0::ButtonWakeEXT0(gpio_num_t pin, Level wakeLevel, ButtonConfig cfg)
    : _pin(pin), _wakeLevel(wakeLevel), _cfg(cfg), _shortCb(nullptr), _longCb(nullptr) {}

void ButtonWakeEXT0::begin(void (*shortPressCb)(void), void (*longPressCb)(void))
{
    _shortCb = shortPressCb;
    _longCb = longPressCb;
    pinMode((uint8_t)_pin, (_wakeLevel == WakeLow) ? INPUT_PULLUP : INPUT);
    esp_sleep_enable_ext0_wakeup(_pin, (_wakeLevel == WakeHigh) ? 1 : 0);
}

bool ButtonWakeEXT0::readButton() const 
{
    int v = digitalRead((uint8_t)_pin);
    return (_wakeLevel == WakeLow) ? (v == LOW) : (v == HIGH);
}

void ButtonWakeEXT0::update() 
{
    bool raw = readButton();
    uint32_t now = millis();

    if (raw != _lastStableState) 
    {
        if (now - _lastDebounceMillis >= _cfg.debounceMs) 
        {
            _lastStableState = raw;
            _lastDebounceMillis = now;
            if (raw) 
            {
                _pressed = true;
                _pressStartMs = now;
            } 
            else 
            {
                if (_pressed) 
                {
                    uint32_t duration = now - _pressStartMs;
                    _pressed = false;
                    if (duration >= _cfg.longPressMs) { if (_longCb) _longCb(); } 
                    else { if (_shortCb) _shortCb(); }
                }
            }
        }
    } else { _lastDebounceMillis = now; }
}

void ButtonWakeEXT0::enterDeepSleep(uint64_t sleepTimeUs) 
{
    if (sleepTimeUs > 0) esp_sleep_enable_timer_wakeup(sleepTimeUs);
    esp_deep_sleep_start();
}

bool ButtonWakeEXT0::isWakeFromExt0() const 
{
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
}
