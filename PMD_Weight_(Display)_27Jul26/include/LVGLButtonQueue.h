#ifndef LVGL_BUTTON_QUEUE_H
#define LVGL_BUTTON_QUEUE_H

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <stdint.h>

// Event codes for the Master State Machine
enum class ButtonEvent : uint8_t 
{
    CLICKED = 1
};

// Global queue handle
extern QueueHandle_t lvglButtonQueue;

// Function to initialize the queue (called once in setup)
inline void initLVGLButtonQueue() 
{
    // Queue size of 1 is sufficient, as only the latest click matters
    lvglButtonQueue = xQueueCreate(1, sizeof(ButtonEvent));
}

#endif // LVGL_BUTTON_QUEUE_H
