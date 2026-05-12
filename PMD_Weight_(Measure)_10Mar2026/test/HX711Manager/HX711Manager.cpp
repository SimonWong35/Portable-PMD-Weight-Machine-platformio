#include "HX711Manager.h"

HX711Manager::HX711Manager(uint8_t dout_pin, uint8_t sck_pin) : _dout(dout_pin), _sck(sck_pin) {}

void HX711Manager::begin(float scale, long offset) 
{
    _hx.begin(_dout, _sck);
    _hx.set_scale(scale);
    
    if (offset != 0) {
        _hx.set_offset(offset);
    } else {
        if (_hx.wait_ready_timeout(1000)) _hx.tare(10);
    }
}

float HX711Manager::readWeight() {
    return _hx.get_units(5);
}

long HX711Manager::readRaw() {
    return _hx.read_average(5);
}

void HX711Manager::tare(uint8_t samples) {
    if (_hx.wait_ready_timeout(500)) _hx.tare(samples);
}
