#include "LEDStatus.h"

LEDStatus::LEDStatus(uint8_t greenPin, uint8_t redPin, bool greenActiveHigh, bool redActiveHigh)
    : _greenPin(greenPin), _redPin(redPin), _greenActiveHigh(greenActiveHigh), _redActiveHigh(redActiveHigh) 
{
    _mutex = xSemaphoreCreateMutex();
}

void LEDStatus::begin() 
{
    pinMode(_greenPin, OUTPUT);
    pinMode(_redPin, OUTPUT);
    greenOff();
    redOff();

    // Task for Green LED
    xTaskCreatePinnedToCore(greenTaskThunk, "GreenLEDTask", 2048, this, 1, NULL, 1);
    // Task for Red LED
    xTaskCreatePinnedToCore(redTaskThunk, "RedLEDTask", 2048, this, 1, NULL, 1);
}

void LEDStatus::setGreenPattern(GreenPattern p) 
{
    if (xSemaphoreTake(_mutex, portMAX_DELAY)) 
    {
        _gPattern = p;
        xSemaphoreGive(_mutex);
    }
}

void LEDStatus::setRedPattern(RedPattern p) 
{
    if (xSemaphoreTake(_mutex, portMAX_DELAY)) 
    {
        _rPattern = p;
        xSemaphoreGive(_mutex);
    }
}

// Thunks
void LEDStatus::greenTaskThunk(void *p) { static_cast<LEDStatus*>(p)->greenLoop(); }
void LEDStatus::redTaskThunk(void *p)   { static_cast<LEDStatus*>(p)->redLoop(); }

// --- Green LED Logic ---
void LEDStatus::greenLoop() 
{
    while (true) 
    {
        xSemaphoreTake(_mutex, portMAX_DELAY);
        GreenPattern p = _gPattern;
        xSemaphoreGive(_mutex);

        switch (p) 
        {
            case G_POWER_UP:
                for(int i=0; i<2; i++) 
                {
                    greenOn(); vTaskDelay(pdMS_TO_TICKS(200));
                    greenOff(); vTaskDelay(pdMS_TO_TICKS(200));
                }
                setGreenPattern(G_OFF); // Reset to OFF after one-shot
                break;

            case G_HEARTBEAT:
                greenOn(); vTaskDelay(pdMS_TO_TICKS(300));
                greenOff(); vTaskDelay(pdMS_TO_TICKS(300));
                break;

            case G_TROUBLE:
                greenOn();
                vTaskDelay(pdMS_TO_TICKS(100));
                break;

            default:
                greenOff();
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
        }
    }
}

// --- Red LED Logic ---
void LEDStatus::redLoop() 
{
    while (true) 
    {
        xSemaphoreTake(_mutex, portMAX_DELAY);
        RedPattern p = _rPattern;
        xSemaphoreGive(_mutex);

        switch (p) 
        {
            case R_SENSOR_READ:
                redOn(); vTaskDelay(pdMS_TO_TICKS(100));
                redOff(); vTaskDelay(pdMS_TO_TICKS(100));
                break;

            case R_SENSOR_CAL:
                redOn(); vTaskDelay(pdMS_TO_TICKS(200));
                redOff(); vTaskDelay(pdMS_TO_TICKS(600));
                break;

            case R_DEEP_SLEEP:
                for(int i=0; i<4; i++) 
                {
                    redOn(); vTaskDelay(pdMS_TO_TICKS(200));
                    redOff(); vTaskDelay(pdMS_TO_TICKS(200));
                }
                setRedPattern(R_OFF); // Reset to OFF after one-shot
                break;

            case R_TROUBLE:
                redOn();
                vTaskDelay(pdMS_TO_TICKS(100));
                break;

            default:
                redOff();
                vTaskDelay(pdMS_TO_TICKS(100));
                break;
        }
    }
}

